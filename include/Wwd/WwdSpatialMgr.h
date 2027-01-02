#ifndef GRUNTZ_WWD_WWDSPATIALMGR_H
#define GRUNTZ_WWD_WWDSPATIALMGR_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>
#include <RectMacros.h>
#include <Wap/WwdGridIter.h>
#include <Wwd/WwdGameObjectFlags.h>

class CDynamicMgr;
class CWwdGrid;

GZ_ENUM_CONST_BEGIN(ActiveCenter)
    ACTIVE_CENTER_UNSET = -22222
GZ_ENUM_CONST_END(ActiveCenter)

GZ_ENUM_CONST_BEGIN(OutsideLevelMargin)
    OUTSIDE_LEVEL_MARGIN_X = 320,
    OUTSIDE_LEVEL_MARGIN_Y = 220
GZ_ENUM_CONST_END(OutsideLevelMargin)

inline void SetPoint(POINT* point, i32 x, i32 y) {
    point->x = x;
    point->y = y;
}

class CWwdSpatialMgr {
public:
    CDynamicMgr* m_activeGroup;
    CWwdGrid* m_defaultRegionGrid;
    CWwdGrid* m_largeRegionGrid;
    CWwdGrid* m_smallRegionGrid;

    RECT m_defaultRegionRect;
    RECT m_smallRegionRect;
    RECT m_largeRegionRect;
    i32 m_defaultRegionHalfWidth, m_defaultRegionHalfHeight;
    i32 m_largeRegionHalfWidth, m_largeRegionHalfHeight;
    i32 m_smallRegionHalfWidth, m_smallRegionHalfHeight;
    RECT m_levelBounds;
    POINT m_activeCenter;
    CWwdGridIter m_iter;
    CWwdGrid* m_iterationGrid;

    CWwdSpatialMgr();
    ~CWwdSpatialMgr();

    b32 Init(
        CDynamicMgr* owner,
        RECT* levelBounds,
        SIZE* defaultGridCellSize,
        SIZE* largeGridCellSize,
        SIZE* smallGridCellSize,
        SIZE* defaultRegionSize,
        SIZE* largeRegionSize,
        SIZE* smallRegionSize
    );
    void FreeGrids();
    void SetActiveCenter(i32 x, i32 y) {
        SetPoint(&m_activeCenter, x, y);
    }
    void ForgetActiveCenter() {
        m_activeCenter.x = ACTIVE_CENTER_UNSET;
        m_activeCenter.y = ACTIVE_CENTER_UNSET;
    }
    void SetDefaultRegionSize(const SIZE& size) {
        SET_RECT_COMPONENTS(m_defaultRegionRect, 0, 0, size.cx - 1, size.cy - 1);
        m_defaultRegionHalfWidth = size.cx / 2;
        m_defaultRegionHalfHeight = size.cy / 2;
    }
    void SetLargeRegionSize(const SIZE& size) {
        SET_RECT_COMPONENTS(m_largeRegionRect, 0, 0, size.cx - 1, size.cy - 1);
        m_largeRegionHalfWidth = size.cx / 2;
        m_largeRegionHalfHeight = size.cy / 2;
    }
    void SetSmallRegionSize(const SIZE& size) {
        SET_RECT_COMPONENTS(m_smallRegionRect, 0, 0, size.cx - 1, size.cy - 1);
        m_smallRegionHalfWidth = size.cx / 2;
        m_smallRegionHalfHeight = size.cy / 2;
    }
    i32 ActivateAt(i32 centerX, i32 centerY);
    i32 ActivateKeepActiveObjects();
    i32 ActivateKeepActiveFromGrid(CWwdGrid* grid);
    i32 DeactivateIfOutside(
        CWwdGrid* grid,
        const RECT& bounds,
        i32 x,
        i32 y,
        POSITION pos,
        CDynamic* obj,
        WwdRegion* region,
        WwdGameObjectFlags flags
    );
    i32 DeactivateOutside(i32 centerX, i32 centerY);
    i32 Clear();
    void ParkObject(CDynamic* obj);
    i32 ActivateAllObjects();
    i32 ActivateObjectsFromGrid(CWwdGrid* grid);
    i32 ForEach(void(__cdecl* cb)(CDynamic*));
    i32 ForEachGrid(CWwdGrid* grid, void(__cdecl* cb)(CDynamic*));
    CDynamic* GetFirstObject();
    CDynamic* GetNextObject();
};

inline CWwdSpatialMgr::CWwdSpatialMgr() {
    m_activeGroup = NULL;
    m_defaultRegionGrid = NULL;
    m_largeRegionGrid = NULL;
    m_smallRegionGrid = NULL;
    m_iterationGrid = NULL;
}

inline CWwdSpatialMgr::~CWwdSpatialMgr() {
    FreeGrids();
}

#endif // GRUNTZ_WWD_WWDSPATIALMGR_H
