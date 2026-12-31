#include <Gruntz/StdAfx.h>

#include <Gruntz/Brickz.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirection.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/MapCellInline.h>
#include <Gruntz/MapMgr.h>
#include <Gruntz/TileGrid.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TriggerMgrRecords.h>
#include <Wap32/TileGeometry.h>

#include <stddef.h>

#define TRY_DETOUR_STEP(step, x, y, direction)                                                     \
    {                                                                                              \
        *pCell = *step.Set(x, y);                                                                  \
    }                                                                                              \
    {                                                                                              \
        i32 cell = g_gameReg->GetTileGrid()->CellFlagsAt(                                          \
            pCell->m_x >> TILE_SHIFT_PX,                                                           \
            pCell->m_y >> TILE_SHIFT_PX                                                            \
        );                                                                                         \
        *pFlags = cell;                                                                            \
        if (IsCellPassable(cell, blockedMask, passableMask)) {                                     \
            return direction;                                                                      \
        }                                                                                          \
    }

#define TRY_DETOUR_DIAGONAL(step, ySide, xSide, x, y, direction)                                   \
    {                                                                                              \
        *pCell = *step.Set(x, y);                                                                  \
    }                                                                                              \
    {                                                                                              \
        i32 cell = g_gameReg->GetTileGrid()->CellFlagsAt(                                          \
            pCell->m_x >> TILE_SHIFT_PX,                                                           \
            pCell->m_y >> TILE_SHIFT_PX                                                            \
        );                                                                                         \
        *pFlags = cell;                                                                            \
        if (IsCellPassable(cell, blockedMask, passableMask)) {                                     \
            ySide.Set(lastX, y);                                                                   \
            xSide.Set(x, lastY);                                                                   \
            sideY = g_gameReg->GetTileGrid()->CellFlagsAt(                                         \
                ySide.m_x >> TILE_SHIFT_PX,                                                        \
                ySide.m_y >> TILE_SHIFT_PX                                                         \
            );                                                                                     \
            i32 sideX = g_gameReg->GetTileGrid()->CellFlagsAt(                                     \
                xSide.m_x >> TILE_SHIFT_PX,                                                        \
                xSide.m_y >> TILE_SHIFT_PX                                                         \
            );                                                                                     \
            if ((sideY & BRICKZ_CELL_ROUTE_MASKB) != 0                                             \
                && (sideX & BRICKZ_CELL_ROUTE_MASKB) != 0) {                                       \
                return direction;                                                                  \
            }                                                                                      \
        }                                                                                          \
    }

#define TRY_DETOUR_DIAGONAL_COPY(step, ySide, xSide, x, y, direction)                              \
    {                                                                                              \
        *pCell = *step.Set(x, y);                                                                  \
    }                                                                                              \
    {                                                                                              \
        i32 cell = g_gameReg->GetTileGrid()->CellFlagsAt(                                          \
            pCell->m_x >> TILE_SHIFT_PX,                                                           \
            pCell->m_y >> TILE_SHIFT_PX                                                            \
        );                                                                                         \
        *pFlags = cell;                                                                            \
        if (IsCellPassable(cell, blockedMask, passableMask)) {                                     \
            Coord sideYStep = *ySide.Set(lastX, y);                                                \
            Coord sideXStep = *xSide.Set(x, lastY);                                                \
            sideY = g_gameReg->GetTileGrid()->CellFlagsAt(                                         \
                sideYStep.m_x >> TILE_SHIFT_PX,                                                    \
                sideYStep.m_y >> TILE_SHIFT_PX                                                     \
            );                                                                                     \
            i32 sideX = g_gameReg->GetTileGrid()->CellFlagsAt(                                     \
                sideXStep.m_x >> TILE_SHIFT_PX,                                                    \
                sideXStep.m_y >> TILE_SHIFT_PX                                                     \
            );                                                                                     \
            if ((sideY & BRICKZ_CELL_ROUTE_MASKB) != 0                                             \
                && (sideX & BRICKZ_CELL_ROUTE_MASKB) != 0) {                                       \
                return direction;                                                                  \
            }                                                                                      \
        }                                                                                          \
    }

// @early-stop
RVA(0x0006f2f0, 0x5248)
GruntDirectionCell __stdcall FindDetourStep(
    CGrunt* grunt,
    i32 goalX,
    i32 goalY,
    i32 unusedX,
    i32 unusedY,
    GruntDirection dir,
    Coord* pCell,
    i32* pFlags
) {
    Coord northEastGoalNorthWestStep;
    Coord northEastGoalWestStep;
    Coord northEastGoalNorthEastStep;
    Coord northEastGoalEastStep;
    Coord northWestGoalNorthEastStep;
    Coord northWestGoalEastStep;
    Coord northWestGoalNorthWestStep;
    Coord northWestGoalWestStep;
    Coord northAlignedGoalNorthWestStep;
    Coord northAlignedGoalNorthEastStep;
    Coord northAlignedGoalWestStep;
    Coord northAlignedGoalEastStep;
    Coord southEastGoalSouthWestStep;
    Coord southEastGoalWestStep;
    Coord southEastGoalSouthEastStep;
    Coord southEastGoalEastStep;
    Coord southWestGoalSouthEastStep;
    Coord southWestGoalEastStep;
    Coord southWestGoalSouthWestStep;
    Coord southWestGoalWestStep;
    Coord southAlignedGoalSouthWestStep;
    Coord southAlignedGoalSouthEastStep;
    Coord southAlignedGoalWestStep;
    Coord southAlignedGoalEastStep;
    Coord eastSouthGoalNorthEastStep;
    Coord eastSouthGoalNorthStep;
    Coord eastSouthGoalSouthEastStep;
    Coord eastSouthGoalSouthStep;
    Coord eastNorthGoalSouthEastStep;
    Coord eastNorthGoalSouthStep;
    Coord eastNorthGoalNorthEastStep;
    Coord eastNorthGoalNorthStep;
    Coord eastAlignedGoalNorthEastStep;
    Coord eastAlignedGoalSouthEastStep;
    Coord eastAlignedGoalNorthStep;
    Coord eastAlignedGoalSouthStep;
    Coord westSouthGoalNorthWestStep;
    Coord westSouthGoalNorthStep;
    Coord westSouthGoalSouthWestStep;
    Coord westSouthGoalSouthStep;
    Coord westNorthGoalSouthWestStep;
    Coord westNorthGoalSouthStep;
    Coord westNorthGoalNorthWestStep;
    Coord westNorthGoalNorthStep;
    Coord westAlignedGoalNorthWestStep;
    Coord westAlignedGoalSouthWestStep;
    Coord westAlignedGoalNorthStep;
    Coord westAlignedGoalSouthStep;
    Coord northEastXDeltaLessNorthStep;
    Coord northEastXDeltaLessNorthWestStep;
    Coord northEastXDeltaLessEastStep;
    Coord northEastXDeltaLessSouthEastStep;
    Coord northEastXDeltaGreaterEastStep;
    Coord northEastXDeltaGreaterSouthEastStep;
    Coord northEastXDeltaGreaterNorthStep;
    Coord northEastXDeltaGreaterNorthWestStep;
    Coord northEastEqualDeltasNorthStep;
    Coord northEastEqualDeltasEastStep;
    Coord northEastEqualDeltasNorthWestStep;
    Coord northEastEqualDeltasSouthEastStep;
    Coord southEastXDeltaLessSouthStep;
    Coord southEastXDeltaLessSouthWestStep;
    Coord southEastXDeltaLessEastStep;
    Coord southEastXDeltaLessNorthEastStep;
    Coord southEastXDeltaGreaterEastStep;
    Coord southEastXDeltaGreaterNorthEastStep;
    Coord southEastXDeltaGreaterSouthStep;
    Coord southEastXDeltaGreaterSouthWestStep;
    Coord southEastEqualDeltasSouthStep;
    Coord southEastEqualDeltasEastStep;
    Coord southEastEqualDeltasSouthWestStep;
    Coord southEastEqualDeltasNorthEastStep;
    Coord northWestXDeltaLessNorthStep;
    Coord northWestXDeltaLessNorthEastStep;
    Coord northWestXDeltaLessWestStep;
    Coord northWestXDeltaLessSouthWestStep;
    Coord northWestXDeltaGreaterWestStep;
    Coord northWestXDeltaGreaterSouthWestStep;
    Coord northWestXDeltaGreaterNorthStep;
    Coord northWestXDeltaGreaterNorthEastStep;
    Coord northWestEqualDeltasNorthStep;
    Coord northWestEqualDeltasWestStep;
    Coord northWestEqualDeltasNorthEastStep;
    Coord northWestEqualDeltasSouthWestStep;
    Coord southWestXDeltaLessSouthStep;
    Coord southWestXDeltaLessSouthEastStep;
    Coord southWestXDeltaLessWestStep;
    Coord southWestXDeltaLessNorthWestStep;
    Coord southWestXDeltaGreaterWestStep;
    Coord southWestXDeltaGreaterNorthWestStep;
    Coord southWestXDeltaGreaterSouthStep;
    Coord southWestXDeltaGreaterSouthEastStep;
    Coord southWestEqualDeltasSouthStep;
    Coord southWestEqualDeltasWestStep;
    Coord southWestEqualDeltasSouthEastStep;
    Coord southWestEqualDeltasNorthWestStep;
    Coord northEastGoalNorthWestNorthSide;
    Coord northEastGoalNorthWestWestSide;
    Coord northEastGoalNorthEastNorthSide;
    Coord northEastGoalNorthEastEastSide;
    Coord northWestGoalNorthEastNorthSide;
    Coord northWestGoalNorthEastEastSide;
    Coord northWestGoalNorthWestNorthSide;
    Coord northWestGoalNorthWestWestSide;
    Coord northAlignedGoalNorthWestNorthSide;
    Coord northAlignedGoalNorthWestWestSide;
    Coord northAlignedGoalNorthEastNorthSide;
    Coord northAlignedGoalNorthEastEastSide;
    Coord southEastGoalSouthWestSouthSide;
    Coord southEastGoalSouthWestWestSide;
    Coord southEastGoalSouthEastSouthSide;
    Coord southEastGoalSouthEastEastSide;
    Coord southWestGoalSouthEastSouthSide;
    Coord southWestGoalSouthEastEastSide;
    Coord southWestGoalSouthWestSouthSide;
    Coord southWestGoalSouthWestWestSide;
    Coord southAlignedGoalSouthWestSouthSide;
    Coord southAlignedGoalSouthWestWestSide;
    Coord southAlignedGoalSouthEastSouthSide;
    Coord southAlignedGoalSouthEastEastSide;
    Coord eastSouthGoalNorthEastNorthSide;
    Coord eastSouthGoalNorthEastEastSide;
    Coord eastSouthGoalSouthEastSouthSide;
    Coord eastSouthGoalSouthEastEastSide;
    Coord eastNorthGoalSouthEastSouthSide;
    Coord eastNorthGoalSouthEastEastSide;
    Coord eastNorthGoalNorthEastNorthSide;
    Coord eastNorthGoalNorthEastEastSide;
    Coord eastAlignedGoalNorthEastNorthSide;
    Coord eastAlignedGoalNorthEastEastSide;
    Coord eastAlignedGoalSouthEastSouthSide;
    Coord eastAlignedGoalSouthEastEastSide;
    Coord westSouthGoalNorthWestNorthSide;
    Coord westSouthGoalNorthWestWestSide;
    Coord westSouthGoalSouthWestSouthSide;
    Coord westSouthGoalSouthWestWestSide;
    Coord westNorthGoalSouthWestSouthSide;
    Coord westNorthGoalSouthWestWestSide;
    Coord westNorthGoalNorthWestNorthSide;
    Coord westNorthGoalNorthWestWestSide;
    Coord westAlignedGoalNorthWestNorthSide;
    Coord westAlignedGoalNorthWestWestSide;
    Coord westAlignedGoalSouthWestSouthSide;
    Coord westAlignedGoalSouthWestWestSide;
    Coord northEastXDeltaLessNorthWestNorthSide;
    Coord northEastXDeltaLessNorthWestWestSide;
    Coord northEastXDeltaLessSouthEastSouthSide;
    Coord northEastXDeltaLessSouthEastEastSide;
    Coord northEastXDeltaGreaterSouthEastSouthSide;
    Coord northEastXDeltaGreaterSouthEastEastSide;
    Coord northEastXDeltaGreaterNorthWestNorthSide;
    Coord northEastXDeltaGreaterNorthWestWestSide;
    Coord northEastEqualDeltasNorthWestNorthSide;
    Coord northEastEqualDeltasNorthWestWestSide;
    Coord northEastEqualDeltasSouthEastSouthSide;
    Coord northEastEqualDeltasSouthEastEastSide;
    Coord southEastXDeltaLessSouthWestSouthSide;
    Coord southEastXDeltaLessSouthWestWestSide;
    Coord southEastXDeltaLessNorthEastNorthSide;
    Coord southEastXDeltaLessNorthEastEastSide;
    Coord southEastXDeltaGreaterNorthEastNorthSide;
    Coord southEastXDeltaGreaterNorthEastEastSide;
    Coord southEastXDeltaGreaterSouthWestSouthSide;
    Coord southEastXDeltaGreaterSouthWestWestSide;
    Coord southEastEqualDeltasSouthWestSouthSide;
    Coord southEastEqualDeltasSouthWestWestSide;
    Coord southEastEqualDeltasNorthEastNorthSide;
    Coord southEastEqualDeltasNorthEastEastSide;
    Coord northWestXDeltaLessNorthEastNorthSide;
    Coord northWestXDeltaLessNorthEastEastSide;
    Coord northWestXDeltaLessSouthWestSouthSide;
    Coord northWestXDeltaLessSouthWestWestSide;
    Coord northWestXDeltaGreaterSouthWestSouthSide;
    Coord northWestXDeltaGreaterSouthWestWestSide;
    Coord northWestXDeltaGreaterNorthEastNorthSide;
    Coord northWestXDeltaGreaterNorthEastEastSide;
    Coord northWestEqualDeltasNorthEastNorthSide;
    Coord northWestEqualDeltasNorthEastEastSide;
    Coord northWestEqualDeltasSouthWestSouthSide;
    Coord northWestEqualDeltasSouthWestWestSide;
    Coord southWestXDeltaLessSouthEastSouthSide;
    Coord southWestXDeltaLessSouthEastEastSide;
    Coord southWestXDeltaLessNorthWestNorthSide;
    Coord southWestXDeltaLessNorthWestWestSide;
    Coord southWestXDeltaGreaterNorthWestNorthSide;
    Coord southWestXDeltaGreaterNorthWestWestSide;
    Coord southWestXDeltaGreaterSouthEastSouthSide;
    Coord southWestXDeltaGreaterSouthEastEastSide;
    Coord southWestEqualDeltasSouthEastSouthSide;
    Coord southWestEqualDeltasSouthEastEastSide;
    Coord southWestEqualDeltasNorthWestNorthSide;
    Coord southWestEqualDeltasNorthWestWestSide;

    i32 sideY;
    Coord entrance = grunt->EntrancePx();
    if (entrance.m_x == goalX && entrance.m_y == goalY) {
        return s_gruntDirCenter;
    }
    i32 blockedMask = grunt->GetArrivalFlags() | BRICKZ_CELL_OCCUPIED;
    i32 lastX = grunt->m_lastTilePx.m_x;
    i32 lastY = grunt->m_lastTilePx.m_y;
    i32 passableMask = grunt->m_passableMask;
    switch (dir) {
        case DIR_NORTH:
            if (grunt->EntrancePx().m_x < goalX) {
                {
                    *pCell =
                        *northEastGoalNorthWestStep.Set(lastX - TILE_SIZE_PX, lastY - TILE_SIZE_PX);
                }
                {
                    i32 cell = g_gameReg->GetTileGrid()->CellFlagsAt(
                        pCell->m_x >> TILE_SHIFT_PX,
                        pCell->m_y >> TILE_SHIFT_PX
                    );
                    *pFlags = cell;
                    if (IsCellPassable(cell, blockedMask, passableMask)) {
                        northEastGoalNorthWestNorthSide.Set(lastX, (lastY - TILE_SIZE_PX));
                        northEastGoalNorthWestWestSide.Set((lastX - TILE_SIZE_PX), lastY);
                        sideY = g_gameReg->GetTileGrid()->CellFlagsAt(
                            northEastGoalNorthWestNorthSide.m_x >> TILE_SHIFT_PX,
                            northEastGoalNorthWestNorthSide.m_y >> TILE_SHIFT_PX
                        );
                        i32 sideX = g_gameReg->m_tileGrid->CellFlagsAt(
                            northEastGoalNorthWestWestSide.m_x >> TILE_SHIFT_PX,
                            northEastGoalNorthWestWestSide.m_y >> TILE_SHIFT_PX
                        );
                        if ((sideY & BRICKZ_CELL_ROUTE_MASKB) != 0
                            && (sideX & BRICKZ_CELL_ROUTE_MASKB) != 0) {
                            return s_gruntDirNorthWest;
                        }
                    }
                }
                TRY_DETOUR_STEP(northEastGoalWestStep, lastX - TILE_SIZE_PX, lastY, s_gruntDirWest);
                {
                    *pCell =
                        *northEastGoalNorthEastStep.Set(lastX + TILE_SIZE_PX, lastY - TILE_SIZE_PX);
                }
                {
                    i32 cell = g_gameReg->m_tileGrid->CellFlagsAt(
                        pCell->m_x >> TILE_SHIFT_PX,
                        pCell->m_y >> TILE_SHIFT_PX
                    );
                    *pFlags = cell;
                    if (IsCellPassable(cell, blockedMask, passableMask)) {
                        northEastGoalNorthEastNorthSide.Set(lastX, (lastY - TILE_SIZE_PX));
                        northEastGoalNorthEastEastSide.Set((lastX + TILE_SIZE_PX), lastY);
                        sideY = g_gameReg->GetTileGrid()->CellFlagsAt(
                            northEastGoalNorthEastNorthSide.m_x >> TILE_SHIFT_PX,
                            northEastGoalNorthEastNorthSide.m_y >> TILE_SHIFT_PX
                        );
                        i32 sideX = g_gameReg->GetTileGrid()->CellFlagsAt(
                            northEastGoalNorthEastEastSide.m_x >> TILE_SHIFT_PX,
                            northEastGoalNorthEastEastSide.m_y >> TILE_SHIFT_PX
                        );
                        if ((sideY & BRICKZ_CELL_ROUTE_MASKB) != 0
                            && (sideX & BRICKZ_CELL_ROUTE_MASKB) != 0) {
                            return s_gruntDirNorthEast;
                        }
                    }
                }
                TRY_DETOUR_STEP(northEastGoalEastStep, lastX + TILE_SIZE_PX, lastY, s_gruntDirEast);
                return s_gruntDirCenter;
            } else if (grunt->EntrancePx().m_x > goalX) {
                TRY_DETOUR_DIAGONAL(
                    northWestGoalNorthEastStep,
                    northWestGoalNorthEastNorthSide,
                    northWestGoalNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthEast
                );
                TRY_DETOUR_STEP(northWestGoalEastStep, lastX + TILE_SIZE_PX, lastY, s_gruntDirEast);
                TRY_DETOUR_DIAGONAL(
                    northWestGoalNorthWestStep,
                    northWestGoalNorthWestNorthSide,
                    northWestGoalNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthWest
                );
                TRY_DETOUR_STEP(northWestGoalWestStep, lastX - TILE_SIZE_PX, lastY, s_gruntDirWest);
                return s_gruntDirCenter;
            } else {
                TRY_DETOUR_DIAGONAL(
                    northAlignedGoalNorthWestStep,
                    northAlignedGoalNorthWestNorthSide,
                    northAlignedGoalNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthWest
                );
                TRY_DETOUR_DIAGONAL(
                    northAlignedGoalNorthEastStep,
                    northAlignedGoalNorthEastNorthSide,
                    northAlignedGoalNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthEast
                );
                TRY_DETOUR_STEP(
                    northAlignedGoalWestStep,
                    lastX - TILE_SIZE_PX,
                    lastY,
                    s_gruntDirWest
                );
                TRY_DETOUR_STEP(
                    northAlignedGoalEastStep,
                    lastX + TILE_SIZE_PX,
                    lastY,
                    s_gruntDirEast
                );
                return s_gruntDirCenter;
            }
            break;
        case DIR_SOUTH:
            if (grunt->EntrancePx().m_x < goalX) {
                TRY_DETOUR_DIAGONAL(
                    southEastGoalSouthWestStep,
                    southEastGoalSouthWestSouthSide,
                    southEastGoalSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthWest
                );
                TRY_DETOUR_STEP(southEastGoalWestStep, lastX - TILE_SIZE_PX, lastY, s_gruntDirWest);
                TRY_DETOUR_DIAGONAL(
                    southEastGoalSouthEastStep,
                    southEastGoalSouthEastSouthSide,
                    southEastGoalSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthEast
                );
                TRY_DETOUR_STEP(southEastGoalEastStep, lastX + TILE_SIZE_PX, lastY, s_gruntDirEast);
                return s_gruntDirCenter;
            } else if (grunt->EntrancePx().m_x > goalX) {
                TRY_DETOUR_DIAGONAL(
                    southWestGoalSouthEastStep,
                    southWestGoalSouthEastSouthSide,
                    southWestGoalSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthEast
                );
                TRY_DETOUR_STEP(southWestGoalEastStep, lastX + TILE_SIZE_PX, lastY, s_gruntDirEast);
                TRY_DETOUR_DIAGONAL(
                    southWestGoalSouthWestStep,
                    southWestGoalSouthWestSouthSide,
                    southWestGoalSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthWest
                );
                TRY_DETOUR_STEP(southWestGoalWestStep, lastX - TILE_SIZE_PX, lastY, s_gruntDirWest);
            } else {
                TRY_DETOUR_DIAGONAL(
                    southAlignedGoalSouthWestStep,
                    southAlignedGoalSouthWestSouthSide,
                    southAlignedGoalSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthWest
                );
                TRY_DETOUR_DIAGONAL(
                    southAlignedGoalSouthEastStep,
                    southAlignedGoalSouthEastSouthSide,
                    southAlignedGoalSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthEast
                );
                TRY_DETOUR_STEP(
                    southAlignedGoalWestStep,
                    lastX - TILE_SIZE_PX,
                    lastY,
                    s_gruntDirWest
                );
                TRY_DETOUR_STEP(
                    southAlignedGoalEastStep,
                    lastX + TILE_SIZE_PX,
                    lastY,
                    s_gruntDirEast
                );
            }
            break;
        case DIR_EAST:
            if (grunt->EntrancePx().m_y < goalY) {
                TRY_DETOUR_DIAGONAL(
                    eastSouthGoalNorthEastStep,
                    eastSouthGoalNorthEastNorthSide,
                    eastSouthGoalNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthEast
                );
                TRY_DETOUR_STEP(
                    eastSouthGoalNorthStep,
                    lastX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorth
                );
                TRY_DETOUR_DIAGONAL(
                    eastSouthGoalSouthEastStep,
                    eastSouthGoalSouthEastSouthSide,
                    eastSouthGoalSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthEast
                );
                TRY_DETOUR_STEP(
                    eastSouthGoalSouthStep,
                    lastX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouth
                );
                return s_gruntDirCenter;
            } else if (grunt->EntrancePx().m_y > goalY) {
                TRY_DETOUR_DIAGONAL(
                    eastNorthGoalSouthEastStep,
                    eastNorthGoalSouthEastSouthSide,
                    eastNorthGoalSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthEast
                );
                TRY_DETOUR_STEP(
                    eastNorthGoalSouthStep,
                    lastX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouth
                );
                TRY_DETOUR_DIAGONAL(
                    eastNorthGoalNorthEastStep,
                    eastNorthGoalNorthEastNorthSide,
                    eastNorthGoalNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthEast
                );
                TRY_DETOUR_STEP(
                    eastNorthGoalNorthStep,
                    lastX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorth
                );
                return s_gruntDirCenter;
            } else {
                TRY_DETOUR_DIAGONAL(
                    eastAlignedGoalNorthEastStep,
                    eastAlignedGoalNorthEastNorthSide,
                    eastAlignedGoalNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthEast
                );
                TRY_DETOUR_DIAGONAL(
                    eastAlignedGoalSouthEastStep,
                    eastAlignedGoalSouthEastSouthSide,
                    eastAlignedGoalSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthEast
                );
                TRY_DETOUR_STEP(
                    eastAlignedGoalNorthStep,
                    lastX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorth
                );
                TRY_DETOUR_STEP(
                    eastAlignedGoalSouthStep,
                    lastX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouth
                );
                return s_gruntDirCenter;
            }
            break;
        case DIR_WEST:
            if (grunt->EntrancePx().m_y < goalY) {
                TRY_DETOUR_DIAGONAL(
                    westSouthGoalNorthWestStep,
                    westSouthGoalNorthWestNorthSide,
                    westSouthGoalNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthWest
                );
                TRY_DETOUR_STEP(
                    westSouthGoalNorthStep,
                    lastX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorth
                );
                {
                    *pCell =
                        *westSouthGoalSouthWestStep.Set(lastX - TILE_SIZE_PX, lastY + TILE_SIZE_PX);
                }
                {
                    i32 cell = g_gameReg->GetTileGrid()->CellFlagsAt(
                        pCell->m_x >> TILE_SHIFT_PX,
                        pCell->m_y >> TILE_SHIFT_PX
                    );
                    *pFlags = cell;
                    if (IsCellPassable(cell, blockedMask, passableMask)) {
                        westSouthGoalSouthWestSouthSide.Set(lastX, (lastY + TILE_SIZE_PX));
                        westSouthGoalSouthWestWestSide.Set((lastX - TILE_SIZE_PX), lastY);
                        sideY = g_gameReg->GetTileGrid()->CellFlagsAt(
                            westSouthGoalSouthWestSouthSide.m_x >> TILE_SHIFT_PX,
                            westSouthGoalSouthWestSouthSide.m_y >> TILE_SHIFT_PX
                        );
                        i32 sideX = g_gameReg->m_tileGrid->CellFlagsAt(
                            westSouthGoalSouthWestWestSide.m_x >> TILE_SHIFT_PX,
                            westSouthGoalSouthWestWestSide.m_y >> TILE_SHIFT_PX
                        );
                        if ((sideY & BRICKZ_CELL_ROUTE_MASKB) != 0
                            && (sideX & BRICKZ_CELL_ROUTE_MASKB) != 0) {
                            return s_gruntDirSouthWest;
                        }
                    }
                }
                TRY_DETOUR_STEP(
                    westSouthGoalSouthStep,
                    lastX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouth
                );
                return s_gruntDirCenter;
            } else if (grunt->EntrancePx().m_y > goalY) {
                TRY_DETOUR_DIAGONAL(
                    westNorthGoalSouthWestStep,
                    westNorthGoalSouthWestSouthSide,
                    westNorthGoalSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthWest
                );
                TRY_DETOUR_STEP(
                    westNorthGoalSouthStep,
                    lastX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouth
                );
                TRY_DETOUR_DIAGONAL(
                    westNorthGoalNorthWestStep,
                    westNorthGoalNorthWestNorthSide,
                    westNorthGoalNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthWest
                );
                TRY_DETOUR_STEP(
                    westNorthGoalNorthStep,
                    lastX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorth
                );
            } else {
                TRY_DETOUR_DIAGONAL(
                    westAlignedGoalNorthWestStep,
                    westAlignedGoalNorthWestNorthSide,
                    westAlignedGoalNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthWest
                );
                TRY_DETOUR_DIAGONAL(
                    westAlignedGoalSouthWestStep,
                    westAlignedGoalSouthWestSouthSide,
                    westAlignedGoalSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthWest
                );
                TRY_DETOUR_STEP(
                    westAlignedGoalNorthStep,
                    lastX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorth
                );
                TRY_DETOUR_STEP(
                    westAlignedGoalSouthStep,
                    lastX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouth
                );
            }
            break;
        case DIR_NORTHEAST: {
            i32 deltaY = goalY - grunt->EntrancePx().m_y;
            i32 deltaX = grunt->EntrancePx().m_x - goalX;
            if (deltaX < deltaY) {
                TRY_DETOUR_STEP(
                    northEastXDeltaLessNorthStep,
                    lastX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorth
                );
                TRY_DETOUR_DIAGONAL(
                    northEastXDeltaLessNorthWestStep,
                    northEastXDeltaLessNorthWestNorthSide,
                    northEastXDeltaLessNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthWest
                );
                TRY_DETOUR_STEP(
                    northEastXDeltaLessEastStep,
                    lastX + TILE_SIZE_PX,
                    lastY,
                    s_gruntDirEast
                );
                TRY_DETOUR_DIAGONAL(
                    northEastXDeltaLessSouthEastStep,
                    northEastXDeltaLessSouthEastSouthSide,
                    northEastXDeltaLessSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthEast
                );
            } else if (deltaX > deltaY) {
                TRY_DETOUR_STEP(
                    northEastXDeltaGreaterEastStep,
                    lastX + TILE_SIZE_PX,
                    lastY,
                    s_gruntDirEast
                );
                TRY_DETOUR_DIAGONAL(
                    northEastXDeltaGreaterSouthEastStep,
                    northEastXDeltaGreaterSouthEastSouthSide,
                    northEastXDeltaGreaterSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthEast
                );
                TRY_DETOUR_STEP(
                    northEastXDeltaGreaterNorthStep,
                    lastX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorth
                );
                TRY_DETOUR_DIAGONAL(
                    northEastXDeltaGreaterNorthWestStep,
                    northEastXDeltaGreaterNorthWestNorthSide,
                    northEastXDeltaGreaterNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthWest
                );
                return s_gruntDirCenter;
            } else {
                TRY_DETOUR_STEP(
                    northEastEqualDeltasNorthStep,
                    lastX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorth
                );
                TRY_DETOUR_STEP(
                    northEastEqualDeltasEastStep,
                    lastX + TILE_SIZE_PX,
                    lastY,
                    s_gruntDirEast
                );
                {
                    *pCell = *northEastEqualDeltasNorthWestStep.Set(
                        lastX - TILE_SIZE_PX,
                        lastY - TILE_SIZE_PX
                    );
                }
                {
                    i32 cell = g_gameReg->GetTileGrid()->CellFlagsAt(
                        pCell->m_x >> TILE_SHIFT_PX,
                        pCell->m_y >> TILE_SHIFT_PX
                    );
                    *pFlags = cell;
                    if (IsCellPassable(cell, blockedMask, passableMask)) {
                        Coord* sideYStep = northEastEqualDeltasNorthWestNorthSide.Set(
                            lastX,
                            (lastY - TILE_SIZE_PX)
                        );
                        Coord* sideXStep = northEastEqualDeltasNorthWestWestSide.Set(
                            (lastX - TILE_SIZE_PX),
                            lastY
                        );
                        i32 sideY = g_gameReg->m_tileGrid->CellFlagsAt(
                            sideYStep->m_x >> TILE_SHIFT_PX,
                            sideYStep->m_y >> TILE_SHIFT_PX
                        );
                        i32 sideX = g_gameReg->GetTileGrid()->CellFlagsAt(
                            sideXStep->m_x >> TILE_SHIFT_PX,
                            sideXStep->m_y >> TILE_SHIFT_PX
                        );

                        if ((sideY & BRICKZ_CELL_ROUTE_MASKB) != 0
                            && (sideX & BRICKZ_CELL_ROUTE_MASKB) != 0) {
                            return s_gruntDirNorthWest;
                        }
                    }
                }
                TRY_DETOUR_DIAGONAL_COPY(
                    northEastEqualDeltasSouthEastStep,
                    northEastEqualDeltasSouthEastSouthSide,
                    northEastEqualDeltasSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthEast
                );
            }
            break;
        }
        case DIR_SOUTHEAST: {
            i32 deltaY = grunt->EntrancePx().m_y - goalY;
            i32 deltaX = grunt->EntrancePx().m_x - goalX;
            if (deltaX < deltaY) {
                TRY_DETOUR_STEP(
                    southEastXDeltaLessSouthStep,
                    lastX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouth
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    southEastXDeltaLessSouthWestStep,
                    southEastXDeltaLessSouthWestSouthSide,
                    southEastXDeltaLessSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthWest
                );
                TRY_DETOUR_STEP(
                    southEastXDeltaLessEastStep,
                    lastX + TILE_SIZE_PX,
                    lastY,
                    s_gruntDirEast
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    southEastXDeltaLessNorthEastStep,
                    southEastXDeltaLessNorthEastNorthSide,
                    southEastXDeltaLessNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthEast
                );
                return s_gruntDirCenter;
            } else if (deltaX > deltaY) {
                TRY_DETOUR_STEP(
                    southEastXDeltaGreaterEastStep,
                    lastX + TILE_SIZE_PX,
                    lastY,
                    s_gruntDirEast
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    southEastXDeltaGreaterNorthEastStep,
                    southEastXDeltaGreaterNorthEastNorthSide,
                    southEastXDeltaGreaterNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthEast
                );
                TRY_DETOUR_STEP(
                    southEastXDeltaGreaterSouthStep,
                    lastX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouth
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    southEastXDeltaGreaterSouthWestStep,
                    southEastXDeltaGreaterSouthWestSouthSide,
                    southEastXDeltaGreaterSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthWest
                );
                return s_gruntDirCenter;
            } else {
                TRY_DETOUR_STEP(
                    southEastEqualDeltasSouthStep,
                    lastX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouth
                );
                TRY_DETOUR_STEP(
                    southEastEqualDeltasEastStep,
                    lastX + TILE_SIZE_PX,
                    lastY,
                    s_gruntDirEast
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    southEastEqualDeltasSouthWestStep,
                    southEastEqualDeltasSouthWestSouthSide,
                    southEastEqualDeltasSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthWest
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    southEastEqualDeltasNorthEastStep,
                    southEastEqualDeltasNorthEastNorthSide,
                    southEastEqualDeltasNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthEast
                );
            }
            break;
        }
        case DIR_NORTHWEST: {
            i32 deltaY = goalY - grunt->EntrancePx().m_y;
            i32 deltaX = goalX - grunt->EntrancePx().m_x;
            if (deltaX < deltaY) {
                TRY_DETOUR_STEP(
                    northWestXDeltaLessNorthStep,
                    lastX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorth
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    northWestXDeltaLessNorthEastStep,
                    northWestXDeltaLessNorthEastNorthSide,
                    northWestXDeltaLessNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthEast
                );
                TRY_DETOUR_STEP(
                    northWestXDeltaLessWestStep,
                    lastX - TILE_SIZE_PX,
                    lastY,
                    s_gruntDirWest
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    northWestXDeltaLessSouthWestStep,
                    northWestXDeltaLessSouthWestSouthSide,
                    northWestXDeltaLessSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthWest
                );
            } else if (deltaX > deltaY) {
                TRY_DETOUR_STEP(
                    northWestXDeltaGreaterWestStep,
                    lastX - TILE_SIZE_PX,
                    lastY,
                    s_gruntDirWest
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    northWestXDeltaGreaterSouthWestStep,
                    northWestXDeltaGreaterSouthWestSouthSide,
                    northWestXDeltaGreaterSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthWest
                );
                TRY_DETOUR_STEP(
                    northWestXDeltaGreaterNorthStep,
                    lastX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorth
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    northWestXDeltaGreaterNorthEastStep,
                    northWestXDeltaGreaterNorthEastNorthSide,
                    northWestXDeltaGreaterNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthEast
                );
                return s_gruntDirCenter;
            } else {
                TRY_DETOUR_STEP(
                    northWestEqualDeltasNorthStep,
                    lastX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorth
                );
                TRY_DETOUR_STEP(
                    northWestEqualDeltasWestStep,
                    lastX - TILE_SIZE_PX,
                    lastY,
                    s_gruntDirWest
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    northWestEqualDeltasNorthEastStep,
                    northWestEqualDeltasNorthEastNorthSide,
                    northWestEqualDeltasNorthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthEast
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    northWestEqualDeltasSouthWestStep,
                    northWestEqualDeltasSouthWestSouthSide,
                    northWestEqualDeltasSouthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthWest
                );
                return s_gruntDirCenter;
            }
            break;
        }
        case DIR_SOUTHWEST: {
            i32 deltaY = grunt->EntrancePx().m_y - goalY;
            i32 deltaX = goalX - grunt->EntrancePx().m_x;
            if (deltaX < deltaY) {
                TRY_DETOUR_STEP(
                    southWestXDeltaLessSouthStep,
                    lastX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouth
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    southWestXDeltaLessSouthEastStep,
                    southWestXDeltaLessSouthEastSouthSide,
                    southWestXDeltaLessSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthEast
                );
                TRY_DETOUR_STEP(
                    southWestXDeltaLessWestStep,
                    lastX - TILE_SIZE_PX,
                    lastY,
                    s_gruntDirWest
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    southWestXDeltaLessNorthWestStep,
                    southWestXDeltaLessNorthWestNorthSide,
                    southWestXDeltaLessNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthWest
                );
                return s_gruntDirCenter;
            } else if (deltaX > deltaY) {
                TRY_DETOUR_STEP(
                    southWestXDeltaGreaterWestStep,
                    lastX - TILE_SIZE_PX,
                    lastY,
                    s_gruntDirWest
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    southWestXDeltaGreaterNorthWestStep,
                    southWestXDeltaGreaterNorthWestNorthSide,
                    southWestXDeltaGreaterNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthWest
                );
                TRY_DETOUR_STEP(
                    southWestXDeltaGreaterSouthStep,
                    lastX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouth
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    southWestXDeltaGreaterSouthEastStep,
                    southWestXDeltaGreaterSouthEastSouthSide,
                    southWestXDeltaGreaterSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthEast
                );
                return s_gruntDirCenter;
            } else {
                TRY_DETOUR_STEP(
                    southWestEqualDeltasSouthStep,
                    lastX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouth
                );
                TRY_DETOUR_STEP(
                    southWestEqualDeltasWestStep,
                    lastX - TILE_SIZE_PX,
                    lastY,
                    s_gruntDirWest
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    southWestEqualDeltasSouthEastStep,
                    southWestEqualDeltasSouthEastSouthSide,
                    southWestEqualDeltasSouthEastEastSide,
                    lastX + TILE_SIZE_PX,
                    lastY + TILE_SIZE_PX,
                    s_gruntDirSouthEast
                );
                TRY_DETOUR_DIAGONAL_COPY(
                    southWestEqualDeltasNorthWestStep,
                    southWestEqualDeltasNorthWestNorthSide,
                    southWestEqualDeltasNorthWestWestSide,
                    lastX - TILE_SIZE_PX,
                    lastY - TILE_SIZE_PX,
                    s_gruntDirNorthWest
                );
            }
            break;
        }
        default:
            break;
    }
    return s_gruntDirCenter;
}

// @early-stop
RVA(0x00075af0, 0x111)
CGrunt* CTriggerMgr::FindGruntAtPoint(
    i32 worldX,
    i32 worldY,
    i32* outPlayerIndex,
    i32* outUnitIndex,
    b32 requireExactPosition
) {
    i32 tileX = worldX >> TILE_SHIFT_PX;
    i32 tileY = worldY >> TILE_SHIFT_PX;
    CGruntzMapMgr* tileGrid = g_gameReg->GetTileGrid();
    i32 packedIdentity = tileGrid->OccupantAt(tileX, tileY);
    if (packedIdentity == -1) {
        return NULL;
    }
    i32 playerIndex = GruntIdentity::UnpackPlayerIndex(packedIdentity);
    i32 unitIndex = GruntIdentity::UnpackUnitIndex(packedIdentity);
    CGrunt* grunt = UnitAt(playerIndex, unitIndex);
    if (grunt == NULL || grunt->IsEntranceCommitted() == false) {
        return NULL;
    }

    if (requireExactPosition == false) {
        CGameObject* object = grunt->GetSpriteObject();
        RECT queryBounds;
        queryBounds.top = worldY - GRUNT_BODY_HALF_PX;
        queryBounds.bottom = worldY + GRUNT_BODY_HALF_PX;
        queryBounds.left = worldX - GRUNT_BODY_HALF_PX;
        queryBounds.right = worldX + GRUNT_BODY_HALF_PX;
        i32 gruntLeft = object->m_screenX - GRUNT_BODY_HALF_PX;
        i32 gruntTop = object->m_screenY - GRUNT_BODY_HALF_PX;
        if (queryBounds.left > gruntLeft + GRUNT_BODY_HALF_PX * 2 || queryBounds.right < gruntLeft
            || queryBounds.top > gruntTop + GRUNT_BODY_HALF_PX * 2
            || queryBounds.bottom < gruntTop) {
            return NULL;
        }
        *outPlayerIndex = playerIndex;
        *outUnitIndex = unitIndex;
        return grunt;
    }
    CGameObject* object = grunt->GetSpriteObject();
    if (object->m_screenX != worldX || object->m_screenY != worldY) {
        return NULL;
    }
    *outPlayerIndex = playerIndex;
    *outUnitIndex = unitIndex;
    return grunt;
}

RVA(0x00075c60, 0x1ba)
CGrunt* CTriggerMgr::FindGruntInArea(
    i32 worldX,
    i32 worldY,
    RECT* tileExtents,
    i32* outPlayerIndex,
    i32* outUnitIndex,
    RECT* collisionBounds
) {
    i32 tcol = worldX >> TILE_SHIFT_PX;
    i32 trow = worldY >> TILE_SHIFT_PX;
    RECT rc;
    if (collisionBounds) {
        CopyRect(&rc, collisionBounds);
    } else {
        SetRect(
            &rc,
            worldX - tileExtents->left * TILE_SIZE_PX - GRUNT_BODY_HALF_PX,
            worldY - tileExtents->top * TILE_SIZE_PX - GRUNT_BODY_HALF_PX,
            tileExtents->right * TILE_SIZE_PX + worldX + GRUNT_BODY_HALF_PX,
            tileExtents->bottom * TILE_SIZE_PX + worldY + GRUNT_BODY_HALF_PX
        );
    }
    i32 x = tcol - tileExtents->left - 1;
    i32 xEnd = tileExtents->right + tcol + 1;

    if (static_cast<u32>(x) <= static_cast<u32>(xEnd)) {
        do {
            i32 y = trow - tileExtents->top - 1;
            i32 yEnd = tileExtents->bottom + trow + 1;
            for (; static_cast<u32>(y) <= static_cast<u32>(yEnd); y++) {
                if (static_cast<u32>(x) >= static_cast<u32>(g_gameReg->GetTileGrid()->GetWidth())) {
                    continue;
                }
                if (static_cast<u32>(y)
                    >= static_cast<u32>(g_gameReg->GetTileGrid()->GetHeight())) {
                    continue;
                }
                i32 val = g_gameReg->GetTileGrid()->OccupantAt(x, y);
                if (val == -1) {
                    continue;
                }
                i32 playerIndex = GruntIdentity::UnpackPlayerIndex(val);
                i32 unitIndex = GruntIdentity::UnpackUnitIndex(val);
                CGrunt* g = UnitAt(playerIndex, unitIndex);
                if (!g) {
                    continue;
                }
                if (!g->IsEntranceCommitted()) {
                    continue;
                }
                i32 sx = g->GetSpriteObject()->m_screenX - GRUNT_BODY_HALF_PX;
                i32 sy = g->GetSpriteObject()->m_screenY - GRUNT_BODY_HALF_PX;
                i32 sx2 = sx + GRUNT_BODY_HALF_PX * 2;
                i32 sy2 = sy + GRUNT_BODY_HALF_PX * 2;
                if (rc.left <= sx2 && rc.right >= sx && rc.top <= sy2 && rc.bottom >= sy) {
                    *outPlayerIndex = playerIndex;
                    *outUnitIndex = unitIndex;
                    return g;
                }
            }
            x++;
        } while (static_cast<u32>(x) <= static_cast<u32>(xEnd));
    }
    return NULL;
}
