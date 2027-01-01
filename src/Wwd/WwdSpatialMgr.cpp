#include <Wwd/StdAfx.h>

#include <rva.h>

#include <Wwd/WwdSpatialMgr.h>

#include <DDrawMgr/DynamicMgr.h>
#include <Gruntz/WwdGrid.h>
#include <Gruntz/WwdGridIter.h>
#include <RectMacros.h>
#include <SafeDelete.h>
#include <Wap/CallbackObject.h>
#include <Wap/Wap.h>
#include <Wap32/Object.h>
#include <Wwd/LogicRecordEvent.h>
#include <Wwd/ObjectActivationGrid.h>
#include <Wwd/WwdSpatialMgrInline.h>

RVA(0x00168060, 0x18)
void CObjectActivationGrid::OnFound(WwdRegion* r) {
    CDynamic* obj = r->m_object;
    obj->GetWorld()->GetDynamicMgr()->InsertSorted(obj, true);
}

RVA(0x00168080, 0x1f6)
b32 CWwdSpatialMgr::Init(
    CDynamicMgr* owner,
    RECT* levelBounds,
    SIZE* defaultGridCellSize,
    SIZE* largeGridCellSize,
    SIZE* smallGridCellSize,
    SIZE* defaultRegionSize,
    SIZE* largeRegionSize,
    SIZE* smallRegionSize
) {
    if (owner) {
        m_defaultRegionGrid = new CObjectActivationGrid;
        m_largeRegionGrid = new CObjectActivationGrid;
        m_smallRegionGrid = new CObjectActivationGrid;
        if (m_defaultRegionGrid && m_largeRegionGrid && m_smallRegionGrid
            && m_defaultRegionGrid
                   ->Setup(*levelBounds, defaultGridCellSize->cx, defaultGridCellSize->cy)
            && m_largeRegionGrid->Setup(*levelBounds, largeGridCellSize->cx, largeGridCellSize->cy)
            && m_smallRegionGrid
                   ->Setup(*levelBounds, smallGridCellSize->cx, smallGridCellSize->cy)) {
            SetDefaultRegionSize(*defaultRegionSize);
            SetLargeRegionSize(*largeRegionSize);
            SetSmallRegionSize(*smallRegionSize);
            m_activeGroup = owner;
            SetRect(
                &m_levelBounds,
                levelBounds->left,
                levelBounds->top,
                levelBounds->right,
                levelBounds->bottom
            );
            SetActiveCenter(ACTIVE_CENTER_UNSET, ACTIVE_CENTER_UNSET);
            return true;
        }
    }
    return false;
}

RVA_COMPGEN(0x00168280, 0x1e, ??_GCObjectActivationGrid@@UAEPAXI@Z)
RVA_COMPGEN(0x001682a0, 0x46, ??1CObjectActivationGrid@@UAE@XZ)

RVA(0x001682f0, 0x4a)
void CWwdSpatialMgr::FreeGrids() {
    SAFE_DELETE(m_defaultRegionGrid);
    SAFE_DELETE(m_largeRegionGrid);
    SAFE_DELETE(m_smallRegionGrid);
    m_activeGroup = NULL;
}

RVA(0x00168340, 0xe1)
i32 CWwdSpatialMgr::ActivateAt(i32 centerX, i32 centerY) {
    if (m_activeCenter.x == centerX && m_activeCenter.y == centerY) {
        return 0;
    }
    SetActiveCenter(centerX, centerY);

    RECT r;
    SET_RECT_COMPONENTS(
        r,
        centerX - m_defaultRegionHalfWidth,
        centerY - m_defaultRegionHalfHeight,
        m_defaultRegionHalfWidth + centerX,
        m_defaultRegionHalfHeight + centerY
    );
    i32 n0 = m_defaultRegionGrid->Query(r, true);

    SET_RECT_COMPONENTS(
        r,
        centerX - m_largeRegionHalfWidth,
        centerY - m_largeRegionHalfHeight,
        m_largeRegionHalfWidth + centerX,
        m_largeRegionHalfHeight + centerY
    );
    i32 n1 = m_largeRegionGrid->Query(r, true);

    SET_RECT_COMPONENTS(
        r,
        centerX - m_smallRegionHalfWidth,
        centerY - m_smallRegionHalfHeight,
        m_smallRegionHalfWidth + centerX,
        m_smallRegionHalfHeight + centerY
    );
    i32 n2 = m_smallRegionGrid->Query(r, true);

    return n0 + n1 + n2;
}

RVA(0x00168430, 0x2e)
i32 CWwdSpatialMgr::ActivateKeepActiveObjects() {
    i32 n = ActivateKeepActiveFromGrid(m_defaultRegionGrid);
    n += ActivateKeepActiveFromGrid(m_largeRegionGrid);
    n += ActivateKeepActiveFromGrid(m_smallRegionGrid);
    return n;
}

RVA(0x00168460, 0x95)
i32 CWwdSpatialMgr::ActivateKeepActiveFromGrid(CWwdGrid* grid) {
    i32 count = 0;
    CWwdGridIter it;
    for (WwdRegion* region = it.Start(grid, false); region != NULL; region = it.GetNext()) {
        CDynamic* object = region->m_object;
        if (object->HasFlags(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE)
            || HAS(
                static_cast<LogicRecordFlags>(object->GetLogicRecord()->m_flags),
                LOGIC_RECORD_FLAG_KEEP_ACTIVE
            )) {
            m_activeGroup->InsertSorted(object, true);
            grid->Remove(region);
            ++count;
        }
    }
    return count;
}

RVA(0x00168500, 0x3af)
i32 CWwdSpatialMgr::DeactivateOutside(i32 centerX, i32 centerY) {
    i32 count = 0;
    RECT defaultBounds;
    SET_RECT_COMPONENTS(
        defaultBounds,
        centerX - m_defaultRegionHalfWidth,
        centerY - m_defaultRegionHalfHeight,
        m_defaultRegionHalfWidth + centerX,
        m_defaultRegionHalfHeight + centerY
    );
    RECT largeBounds;
    SET_RECT_COMPONENTS(
        largeBounds,
        centerX - m_largeRegionHalfWidth,
        centerY - m_largeRegionHalfHeight,
        centerX + m_largeRegionHalfWidth,
        centerY + m_largeRegionHalfHeight
    );
    RECT smallBounds;
    SET_RECT_COMPONENTS(
        smallBounds,
        centerX - m_smallRegionHalfWidth,
        centerY - m_smallRegionHalfHeight,
        centerX + m_smallRegionHalfWidth,
        centerY + m_smallRegionHalfHeight
    );

    POSITION pos = m_activeGroup->GetHeadPosition();
    while (pos != NULL) {
        POSITION cur = pos;
        CDynamic* obj = m_activeGroup->GetNextObject(pos);
        if (obj->HasFlags(WWD_GAME_OBJECT_FLAG_DELETE_IF_VIEW_OUTSIDE_LEVEL)) {
            // Retail bug: this tests the middle of the view and not the object. The view never
            // leaves the level by that much, so an object with this flag that flies off the map is
            // never deleted.
            if (centerX < m_levelBounds.left - OUTSIDE_LEVEL_MARGIN_X
                || centerX > m_levelBounds.right + OUTSIDE_LEVEL_MARGIN_X
                || centerY < m_levelBounds.top - OUTSIDE_LEVEL_MARGIN_Y
                || centerY > m_levelBounds.bottom + OUTSIDE_LEVEL_MARGIN_Y) {
                if (obj->HasFlags(WWD_GAME_OBJECT_FLAG_DISPATCH_OBJECT_REMOVED)) {
                    CLogic* record = obj->GetLogicRecord();
                    record->SetLogicEvent(ACT_OBJECT_REMOVED);
                    record->Dispatch(obj);
                }
                m_activeGroup->UnregisterObjectAt(cur, obj);
                if (obj != NULL) {
                    delete obj;
                }
                obj = NULL;
            }
        }
        if (obj != NULL && !obj->HasFlags(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE)
            && obj->HasFlags(WWD_GAME_OBJECT_FLAG_WORLD_SPACE)) {
            i32 x = obj->m_screenX;
            i32 y = obj->m_screenY;
            WwdRegion* region = &obj->m_region;
            if (x < m_levelBounds.left) {
                x = m_levelBounds.left;
            }
            if (y < m_levelBounds.top) {
                y = m_levelBounds.top;
            }
            if (x >= m_levelBounds.right) {
                x = m_levelBounds.right;
            }
            if (y >= m_levelBounds.bottom) {
                y = m_levelBounds.bottom;
            }
            region->m_position.x = x;
            region->m_position.y = y;
            WwdGameObjectFlags flags = static_cast<WwdGameObjectFlags>(obj->m_flags);
            if (HAS(flags, WWD_GAME_OBJECT_FLAG_LARGE_ACTIVE_REGION)) {
                count += DeactivateIfOutside(
                    m_largeRegionGrid,
                    largeBounds,
                    x,
                    y,
                    cur,
                    obj,
                    region,
                    flags
                );
            } else if (HAS(flags, WWD_GAME_OBJECT_FLAG_SMALL_ACTIVE_REGION)) {
                count += DeactivateIfOutside(
                    m_smallRegionGrid,
                    smallBounds,
                    x,
                    y,
                    cur,
                    obj,
                    region,
                    flags
                );
            } else {
                count += DeactivateIfOutside(
                    m_defaultRegionGrid,
                    defaultBounds,
                    x,
                    y,
                    cur,
                    obj,
                    region,
                    flags
                );
            }
        }
    }
    return count;
}

RVA(0x001688b0, 0x40)
i32 CWwdSpatialMgr::Clear() {
    i32 n = 0;
    if (m_defaultRegionGrid) {
        n = m_defaultRegionGrid->Clear();
    }
    if (m_largeRegionGrid) {
        n += m_largeRegionGrid->Clear();
    }
    if (m_smallRegionGrid) {
        n += m_smallRegionGrid->Clear();
    }
    if (m_activeGroup) {
        m_activeGroup->PruneOrphans();
    }
    return n;
}

RVA(0x001688f0, 0x6d)
void CWwdSpatialMgr::ParkObject(CDynamic* obj) {
    if (obj->HasFlags(WWD_GAME_OBJECT_FLAG_LARGE_ACTIVE_REGION)) {
        m_largeRegionGrid->Add(&obj->m_region);
        m_activeGroup->RegisterObjectId(obj);
    } else if (obj->HasFlags(WWD_GAME_OBJECT_FLAG_SMALL_ACTIVE_REGION)) {
        m_smallRegionGrid->Add(&obj->m_region);
        m_activeGroup->RegisterObjectId(obj);
    } else {
        m_defaultRegionGrid->Add(&obj->m_region);
        m_activeGroup->RegisterObjectId(obj);
    }
}

RVA(0x00168960, 0x2e)
i32 CWwdSpatialMgr::ActivateAllObjects() {
    i32 activatedCount = ActivateObjectsFromGrid(m_defaultRegionGrid);
    activatedCount += ActivateObjectsFromGrid(m_largeRegionGrid);
    activatedCount += ActivateObjectsFromGrid(m_smallRegionGrid);
    return activatedCount;
}

RVA(0x00168990, 0x85)
i32 CWwdSpatialMgr::ActivateObjectsFromGrid(CWwdGrid* grid) {
    i32 activatedCount = 0;
    CWwdGridIter it;
    for (WwdRegion* region = it.Start(grid, false); region != NULL; region = it.GetNext()) {
        CDynamic* object = region->m_object;
        m_activeGroup->InsertSorted(object, true);
        grid->Remove(region);
        ++activatedCount;
    }
    return activatedCount;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00168a20, 0x46)
i32 CWwdSpatialMgr::ForEach(void(__cdecl* cb)(CDynamic*)) {
    if (cb == NULL) {
        return 0;
    }
    i32 n = ForEachGrid(m_defaultRegionGrid, cb);
    n += ForEachGrid(m_largeRegionGrid, cb);
    n += ForEachGrid(m_smallRegionGrid, cb);
    return n;
}

RVA(0x00168a70, 0x73)
i32 CWwdSpatialMgr::ForEachGrid(CWwdGrid* grid, void(__cdecl* cb)(CDynamic*)) {
    i32 count = 0;
    CWwdGridIter it;
    for (WwdRegion* region = it.Start(grid, false); region != NULL; region = it.GetNext()) {
        cb(region->m_object);
        ++count;
    }
    return count;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00168af0, 0x6d)
CDynamic* CWwdSpatialMgr::GetFirstObject() {
    m_iterationGrid = m_defaultRegionGrid;
    WwdRegion* n = m_iter.Start(m_defaultRegionGrid, false);
    if (n) {
        return n->m_object;
    }
    m_iterationGrid = m_largeRegionGrid;
    n = m_iter.Start(m_largeRegionGrid, false);
    if (n) {
        return n->m_object;
    }
    m_iterationGrid = m_smallRegionGrid;
    n = m_iter.Start(m_smallRegionGrid, false);
    if (n) {
        return n->m_object;
    }
    m_iterationGrid = NULL;
    return NULL;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00168b60, 0x85)
CDynamic* CWwdSpatialMgr::GetNextObject() {
    if (m_iterationGrid == NULL) {
        return NULL;
    }
    WwdRegion* n = m_iter.GetNext();
    if (n) {
        return n->m_object;
    }
    if (m_iterationGrid == m_defaultRegionGrid) {
        m_iterationGrid = m_largeRegionGrid;
        n = m_iter.Start(m_largeRegionGrid, false);
        if (n) {
            return n->m_object;
        }
    }
    if (m_iterationGrid == m_largeRegionGrid) {
        m_iterationGrid = m_smallRegionGrid;
        n = m_iter.Start(m_smallRegionGrid, false);
        if (n) {
            return n->m_object;
        }
    }
    m_iterationGrid = NULL;
    return NULL;
}

RVA_COMPGEN(0x00168bf0, 0x1e, ??_GCWwdGrid@@UAEPAXI@Z)
RVA_COMPGEN(0x00168c10, 0x46, ??1CWwdGrid@@UAE@XZ)
