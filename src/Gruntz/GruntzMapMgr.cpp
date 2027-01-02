#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/GruntzMapMgr.h>

#include <ButeMgr/ButeMgr.h>
#include <Gruntz/BrickTileId.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/BrickzNeighborMacros.h>
#include <Gruntz/BridgeTileId.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/FortressLogic.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/ImageSets.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/StatsMgr.h>
#include <Gruntz/TileCollisionKind.h>
#include <Ints.h>
#include <Logic/UserLogic.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/Archiver.h>
#include <Wwd/DynamicMgr.h>
#include <Wwd/Plane.h>
#include <Wwd/WorldMgr.h>
#include <Wwd/WwdFile.h>

#include <stddef.h>
#include <stdlib.h>

RVA(0x000810f0, 0xa80)
b32 CGruntzMapMgr::Init(unsigned long width, unsigned long height) {
    m_world = g_pGruntzMgr->World();
    CPlane* grid = m_world->m_level->m_mainPlane;
    if (grid == NULL) {
        return false;
    }
    CMapMgr::Init(width, height, NULL);
    m_unusedSaved = 0;

    i32 percent = g_ButeMgr.GetInt("Brickz", "Brown");
    i32 brownThreshold = percent;
    percent = g_ButeMgr.GetInt("Brickz", "Red");
    i32 redThreshold = brownThreshold + percent;
    percent = g_ButeMgr.GetInt("Brickz", "Blue");
    i32 blueThreshold = redThreshold + percent;
    percent = g_ButeMgr.GetInt("Brickz", "Gold");
    i32 goldThreshold = blueThreshold + percent;
    percent = g_ButeMgr.GetInt("Brickz", "Black");
    i32 totalWeight = goldThreshold + percent;

    MapCell* cell = m_cellPool;
    for (u32 tileY = 0; tileY < m_height; tileY++) {
        for (u32 tileX = 0; tileX < m_width; tileX++, cell++) {
            i32 tileId = grid->GetValue(tileX, tileY);
            if (tileId != s_tileInvisible) {
                tileId &= 0xffff;
            }
            cell->m_flags = 0;
            cell->m_occupantId = GRUNT_IDENTITY_NONE;
            cell->m_objectId = 0;
            cell->m_tileId = s_tileInvisible;

            if (g_pGruntzMgr->IsEasyMode()) {
                BridgeTileId bridgeTile = static_cast<BridgeTileId>(tileId);
                if (bridgeTile == BRIDGETILE_CRUMBLE_WATER) {
                    grid->SetValue(tileX, tileY, IDX(BRIDGETILE_WATER_UP));
                    tileId = IDX(BRIDGETILE_WATER_UP);
                } else if (bridgeTile == BRIDGETILE_CRUMBLE_DEATH) {
                    grid->SetValue(tileX, tileY, IDX(BRIDGETILE_DEATH_UP));
                    tileId = IDX(BRIDGETILE_DEATH_UP);
                }
            }

            if (g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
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
                        grid->SetValue(tileX, tileY, tileId);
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
                        grid->SetValue(tileX, tileY, tileId);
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
                        grid->SetValue(tileX, tileY, tileId);
                        break;
                    }
                    default:
                        break;
                }
            }

            ComputeCellFlags(tileX, tileY, tileId);
        }
    }

    CDynamicMgr* childGroup = g_pGruntzMgr->World()->m_dynamicMgr;
    for (CDynamic* obj = childGroup->GetFirstObject(); obj != NULL;
         obj = g_pGruntzMgr->World()->m_dynamicMgr->GetNextObject()) {

        if (obj->m_logicRecord->GetDispatch() == &ExitTrigger) {
            i32 tileX = obj->m_screenX / TILE_SIZE_PX;
            i32 tileY = obj->m_screenY / TILE_SIZE_PX;
            for (i32 xo = -1; xo < 2; xo++) {
                i32 cx = tileX + xo;
                for (i32 yo = -1; yo < 2; yo++) {
                    m_exitCells.Add(g_coordPool.PopCopy(CPoint(cx, tileY + yo)));
                }
            }

            for (i32 k = 0; k < m_exitCells.GetSize(); k++) {
                CPoint* elem = static_cast<CPoint*>(m_exitCells[k]);
                if (elem != NULL && static_cast<u32>(elem->x) < m_width
                    && static_cast<u32>(elem->y) < m_height) {
                    m_cellPool[elem->y * m_width + elem->x].m_flags = IDX(CELL_FLAG_EXIT_AREA);
                    m_cellPool[elem->y * m_width + elem->x].m_tileId = 0;

                    g_coordPool.Push(elem);
                }
            }
            m_exitCells.RemoveAll();
        }
    }

    m_dirty = true;
    return true;
}

RVA(0x00081e10, 0x1a7)
b32 CGruntzMapMgr::FindPathWithEndpointOverrides(
    i32 startX,
    i32 startY,
    i32 goalX,
    i32 goalY,
    CPtrList* outPath,
    i32 clearEndpointFlags,
    i32 blockedMask,
    i32 passableMask
) {
    if (static_cast<u32>(startX) >= GetWidth() || static_cast<u32>(startY) >= GetHeight()
        || static_cast<u32>(goalX) >= GetWidth() || static_cast<u32>(goalY) >= GetHeight()) {
        return false;
    }
    b32 goalWasOccupied = (CellFlagsAtUnchecked(goalX, goalY) & IDX(CELL_FLAG_OCCUPIED)) != 0;
    i32 savedStartOccupantId = m_rows[startY][startX].m_occupantId;
    i32 savedGoalOccupantId = m_rows[goalY][goalX].m_occupantId;
    i32 savedStartFlags = CellFlagsAtUnchecked(startX, startY);
    i32 savedGoalFlags = CellFlagsAtUnchecked(goalX, goalY);
    if (goalWasOccupied != false) {
        CellFlagsAtUnchecked(goalX, goalY) &= ~IDX(CELL_FLAG_OCCUPIED);
    }

    m_rows[startY][startX].m_occupantId = GRUNT_IDENTITY_NONE;
    m_rows[goalY][goalX].m_occupantId = GRUNT_IDENTITY_NONE;
    m_edgeMask = blockedMask & IDX(CELL_FLAG_OCCUPIED);
    if (clearEndpointFlags != 0) {
        CellFlagsAtUnchecked(startX, startY) = 0;
        CellFlagsAtUnchecked(goalX, goalY) = 0;
    }
    blockedMask = CMapMgr::FindPath(
        CPoint(startX, startY),
        CPoint(goalX, goalY),
        outPath,
        blockedMask,
        IDX(CELL_FLAG_NO_DIAGONAL),
        passableMask
    );
    m_edgeMask = 0;
    m_rows[startY][startX].m_occupantId = savedStartOccupantId;
    m_rows[goalY][goalX].m_occupantId = savedGoalOccupantId;
    if (clearEndpointFlags != 0) {
        CellFlagsAtUnchecked(startX, startY) = savedStartFlags;
        CellFlagsAtUnchecked(goalX, goalY) = savedGoalFlags;
    }
    if (goalWasOccupied != false) {
        CellFlagsAtUnchecked(goalX, goalY) |= IDX(CELL_FLAG_OCCUPIED);
    }
    return blockedMask;
}

RVA(0x00082030, 0x1a1)
b32 CGruntzMapMgr::UpdateDiagonals(CGruntzMgr* unused) {
    MapCell* cell = m_cellPool;
    if (m_dirty != false) {
        for (u32 r = 0; r < m_height; r++) {
            for (u32 c = 0; c < m_width; c++) {
                if ((cell->m_flags & IDX(CELL_FLAG_WATER)) != 0) {
                    MapCell* up = NULL;
                    MapCell* down = NULL;
                    MapCell* right = NULL;
                    MapCell* left = NULL;
                    MapCell* ur = NULL;
                    MapCell* dr = NULL;
                    MapCell* dl = NULL;
                    MapCell* ul = NULL;
                    if (r != 0) {
                        up = cell - m_width;
                    }
                    if (r < m_height - 1) {
                        down = cell + m_width;
                    }
                    if (c < m_width - 1) {
                        right = cell + 1;
                    }
                    if (c != 0) {
                        left = cell - 1;
                    }
                    if (up && right) {
                        ur = up + 1;
                    }
                    if (up && left) {
                        ul = up - 1;
                    }
                    if (down && right) {
                        dr = down + 1;
                    }
                    if (down && left) {
                        dl = down - 1;
                    }
                    cell->m_flags &= ~IDX(CELL_FLAG_WATER_CROSSING);
                    if (CELL_NEIGHBORS_OPEN(up, down)) {
                        cell->m_flags |= IDX(CELL_FLAG_WATER_CROSSING);
                    } else if (CELL_NEIGHBORS_OPEN(right, left)) {
                        cell->m_flags |= IDX(CELL_FLAG_WATER_CROSSING);
                    } else if (CELL_NEIGHBORS_OPEN(ur, dl)) {
                        cell->m_flags |= IDX(CELL_FLAG_WATER_CROSSING);
                    } else if (CELL_NEIGHBORS_OPEN(ul, dr)) {
                        cell->m_flags |= IDX(CELL_FLAG_WATER_CROSSING);
                    }
                }
                cell++;
            }
        }
        m_dirty = false;
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00082250, 0x17c)
b32 CGruntzMapMgr::IsDirectPath(i32 x0, i32 y0, i32 x1, i32 y1) {
    if (x0 == x1 && y0 == y1) {
        return true;
    }

    i32 dy, dx;
    dx = x1 - x0;
    dy = y1 - y0;
    if (abs(dx) > abs(dy)) {
        i32 slope = (dy << 16) / dx;
        i32 yacc = y0 << 16;
        if (dx > 0) {
            for (i32 x = x0; x < x1; x++) {
                if (CellFlagsAtUnchecked(x, yacc >> 16) != 0) {
                    return false;
                }
                yacc += slope;
            }
        } else {
            for (i32 x = x0; x > x1; x--) {
                if (CellFlagsAtUnchecked(x, yacc >> 16) != 0) {
                    return false;
                }
                yacc += slope;
            }
        }
    } else {
        i32 slope = (dx << 16) / dy;
        i32 xacc = x0 << 16;
        if (dy > 0) {
            for (i32 y = y0; y < y1; y++) {
                if (CellFlagsAtUnchecked(xacc >> 16, y) != 0) {
                    return false;
                }
                xacc += slope;
            }
        } else {
            for (i32 y = y0; y > y1; y--) {
                if (CellFlagsAtUnchecked(xacc >> 16, y) != 0) {
                    return false;
                }
                xacc += slope;
            }
        }
    }
    return true;
}

RVA(0x00082430, 0x161)
b32 CGruntzMapMgr::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
    if (ar == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_LOAD: {
            ar->Read(&m_unusedSaved, sizeof(m_unusedSaved));
            u32 count;
            ar->Read(&count, sizeof(count));
            RecycleCells();
            m_exitCells.SetSize(count, -1);
            for (u32 i = 0; i < count; i++) {
                CPoint* elem = g_coordPool.Pop();
                ar->Read(elem, sizeof(CPoint));
                m_exitCells.SetAt(i, elem);
            }
            break;
        }
        case SERIAL_SAVE: {
            ar->Write(&m_unusedSaved, sizeof(m_unusedSaved));
            u32 count = m_exitCells.GetSize();
            ar->Write(&count, sizeof(count));
            for (u32 i = 0; i < count; i++) {
                CPoint* elem = static_cast<CPoint*>(m_exitCells.GetAt(i));
                if (elem == NULL) {
                    return false;
                }
                ar->Write(elem, sizeof(CPoint));
            }
            break;
        }
    }

    return CMapMgr::Archive(ar, mode, typeId, payload) != false;
}
