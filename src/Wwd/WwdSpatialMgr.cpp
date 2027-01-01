#include <StdAfx.h>

#include <rva.h>

#include <Wwd/WwdSpatialMgr.h>

#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DynamicMgr.h>
#include <Gruntz/WwdGameObject.h>
#include <Gruntz/WwdGrid.h>
#include <Gruntz/WwdGridIter.h>
#include <RectMacros.h>
#include <SafeDelete.h>
#include <Wap32/Object.h>
#include <Wwd/LogicRecordEvent.h>
#include <Wwd/WwdGridShell.h>
#include <Wwd/WwdSpatialMgrInline.h>

RVA_COMPGEN(0x00163a20, 0x1e, ??_GCWwdGridIter@@UAEPAXI@Z)

RVA(0x00168060, 0x18)
void CObjectActivationGrid::OnFound(WwdRegion* r) {
    CDynamic* obj = r->m_object;
    obj->GetWorld()->ChildGroup()->InsertSorted(obj, 1);
}

RVA(0x00168080, 0x1f6)
b32 CWwdSpatialMgr::Init(
    CDynamicMgr* owner,
    RECT* levelBounds,
    i32* defaultGridCellSize,
    i32* largeGridCellSize,
    i32* smallGridCellSize,
    i32* defaultRegionSize,
    i32* largeRegionSize,
    i32* smallRegionSize
) {
    if (owner) {
        m_defaultRegionGrid = new CObjectActivationGrid;
        m_largeRegionGrid = new CObjectActivationGrid;
        m_smallRegionGrid = new CObjectActivationGrid;
        if (m_defaultRegionGrid && m_largeRegionGrid && m_smallRegionGrid
            && m_defaultRegionGrid
                   ->Setup(*levelBounds, defaultGridCellSize[0], defaultGridCellSize[1])
            && m_largeRegionGrid->Setup(*levelBounds, largeGridCellSize[0], largeGridCellSize[1])
            && m_smallRegionGrid->Setup(*levelBounds, smallGridCellSize[0], smallGridCellSize[1])) {
            SET_RECT_COMPONENTS(
                m_defaultRegionRect,
                0,
                0,
                defaultRegionSize[0] - 1,
                defaultRegionSize[1] - 1
            );
            m_defaultRegionHalfWidth = defaultRegionSize[0] / 2;
            m_defaultRegionHalfHeight = defaultRegionSize[1] / 2;
            SET_RECT_COMPONENTS(
                m_largeRegionRect,
                0,
                0,
                largeRegionSize[0] - 1,
                largeRegionSize[1] - 1
            );
            m_largeRegionHalfWidth = largeRegionSize[0] / 2;
            m_largeRegionHalfHeight = largeRegionSize[1] / 2;
            SET_RECT_COMPONENTS(
                m_smallRegionRect,
                0,
                0,
                smallRegionSize[0] - 1,
                smallRegionSize[1] - 1
            );
            m_smallRegionHalfWidth = smallRegionSize[0] / 2;
            m_smallRegionHalfHeight = smallRegionSize[1] / 2;
            m_activeGroup = owner;
            SetRect(
                &m_levelBounds,
                levelBounds->left,
                levelBounds->top,
                levelBounds->right,
                levelBounds->bottom
            );
            SetActiveCenter(-22222, -22222);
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
    if (m_activeCenter.m_x == centerX && m_activeCenter.m_y == centerY) {
        return 0;
    }
    SetActiveCenter(centerX, centerY);

    WwdRect r;
    r.Init(
        centerX - m_defaultRegionHalfWidth,
        centerY - m_defaultRegionHalfHeight,
        m_defaultRegionHalfWidth + centerX,
        m_defaultRegionHalfHeight + centerY
    );
    i32 n0 = m_defaultRegionGrid->Query(r, 1);

    r.Init(
        centerX - m_largeRegionHalfWidth,
        centerY - m_largeRegionHalfHeight,
        m_largeRegionHalfWidth + centerX,
        m_largeRegionHalfHeight + centerY
    );
    i32 n1 = m_largeRegionGrid->Query(r, 1);

    r.Init(
        centerX - m_smallRegionHalfWidth,
        centerY - m_smallRegionHalfHeight,
        m_smallRegionHalfWidth + centerX,
        m_smallRegionHalfHeight + centerY
    );
    i32 n2 = m_smallRegionGrid->Query(r, 1);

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
    for (WwdRegion* obj = it.Start(grid, 0); obj != NULL; obj = it.GetNext()) {
        CDynamic* record = obj->m_object;
        if (HAS(static_cast<WwdGameObjectFlags>(record->m_flags),
                WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE)
            || HAS(
                static_cast<LogicRecordFlags>(record->GetLogicRecord()->m_flags),
                LOGIC_RECORD_FLAG_KEEP_ACTIVE
            )) {
            m_activeGroup->InsertSorted(record, 1);
            grid->Remove(obj);
            ++count;
        }
    }
    return count;
}

RVA(0x00168500, 0x3af)
i32 CWwdSpatialMgr::DeactivateOutside(i32 centerX, i32 centerY) {
    i32 count = 0;
    WwdRect defaultBounds;
    defaultBounds.Init(
        centerX - m_defaultRegionHalfWidth,
        centerY - m_defaultRegionHalfHeight,
        m_defaultRegionHalfWidth + centerX,
        m_defaultRegionHalfHeight + centerY
    );
    WwdRect largeBounds;
    largeBounds.Init(
        centerX - m_largeRegionHalfWidth,
        centerY - m_largeRegionHalfHeight,
        centerX + m_largeRegionHalfWidth,
        centerY + m_largeRegionHalfHeight
    );
    WwdRect smallBounds;
    smallBounds.Init(
        centerX - m_smallRegionHalfWidth,
        centerY - m_smallRegionHalfHeight,
        centerX + m_smallRegionHalfWidth,
        centerY + m_smallRegionHalfHeight
    );

    POSITION pos = m_activeGroup->GetHeadPosition();
    while (pos != NULL) {
        POSITION cur = pos;
        CWwdGameObject* obj = static_cast<CWwdGameObject*>(m_activeGroup->NextChild(pos));
        if (HAS(static_cast<WwdGameObjectFlags>(obj->m_flags),
                WWD_GAME_OBJECT_FLAG_DELETE_IF_VIEW_OUTSIDE_LEVEL)) {

            if (centerX < m_levelBounds.left - 0x140 || centerX > m_levelBounds.right + 0x140
                || centerY < m_levelBounds.top - 0xdc || centerY > m_levelBounds.bottom + 0xdc) {
                if (HAS(static_cast<WwdGameObjectFlags>(obj->m_flags),
                        WWD_GAME_OBJECT_FLAG_DISPATCH_OBJECT_REMOVED)) {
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
        if (obj != NULL
            && !HAS(
                static_cast<WwdGameObjectFlags>(obj->m_flags),
                WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE
            )
            && HAS(
                static_cast<WwdGameObjectFlags>(obj->m_flags),
                WWD_GAME_OBJECT_FLAG_WORLD_SPACE
            )) {
            i32 x = obj->m_screenX;
            i32 y = obj->m_screenY;
            WwdRegion* r = &obj->m_region;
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
            r->m_position.x = x;
            r->m_position.y = y;
            WwdGameObjectFlags flags = static_cast<WwdGameObjectFlags>(obj->m_flags);
            i32 result;
            if (HAS(flags, WWD_GAME_OBJECT_FLAG_LARGE_ACTIVE_REGION)) {
                CWwdGrid* grid = m_largeRegionGrid;
                if (x >= largeBounds.m_minX && y >= largeBounds.m_minY && x <= largeBounds.m_maxX
                    && y <= largeBounds.m_maxY) {
                    result = 0;
                } else {
                    result = DeactivateRegionObject(grid, cur, obj, r, flags);
                }
            } else if (HAS(flags, WWD_GAME_OBJECT_FLAG_SMALL_ACTIVE_REGION)) {
                CWwdGrid* grid = m_smallRegionGrid;
                if (x >= smallBounds.m_minX && y >= smallBounds.m_minY && x <= smallBounds.m_maxX
                    && y <= smallBounds.m_maxY) {
                    result = 0;
                } else {
                    result = DeactivateRegionObject(grid, cur, obj, r, flags);
                }
            } else {
                CWwdGrid* grid = m_defaultRegionGrid;
                if (x >= defaultBounds.m_minX && y >= defaultBounds.m_minY
                    && x <= defaultBounds.m_maxX && y <= defaultBounds.m_maxY) {
                    result = 0;
                } else {
                    result = DeactivateRegionObject(grid, cur, obj, r, flags);
                }
            }
            count += result;
        }
    }
    return count;
}

RVA(0x001688b0, 0x40)
i32 CWwdSpatialMgr::PruneCount() {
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
void CWwdSpatialMgr::ParkObject(CWwdGameObject* obj) {
    WwdGameObjectFlags flags = static_cast<WwdGameObjectFlags>(obj->m_flags);
    if (HAS(flags, WWD_GAME_OBJECT_FLAG_LARGE_ACTIVE_REGION)) {
        m_largeRegionGrid->Add(&obj->m_region);
        m_activeGroup->RegisterObjectId(obj);
    } else if (HAS(flags, WWD_GAME_OBJECT_FLAG_SMALL_ACTIVE_REGION)) {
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
    CWwdGridIter regionIterator;
    for (WwdRegion* region = regionIterator.Start(grid, 0); region != NULL;
         region = regionIterator.GetNext()) {
        CDynamic* object = region->m_object;
        m_activeGroup->InsertSorted(object, 1);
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
    for (WwdRegion* obj = it.Start(grid, 0); obj != NULL; obj = it.GetNext()) {
        cb(obj->m_object);
        ++count;
    }
    return count;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00168af0, 0x6d)
CDynamic* CWwdSpatialMgr::GetFirstObject() {
    m_iterationGrid = m_defaultRegionGrid;
    WwdRegion* n = m_iter.Start(m_defaultRegionGrid, 0);
    if (n) {
        return n->m_object;
    }
    m_iterationGrid = m_largeRegionGrid;
    n = m_iter.Start(m_largeRegionGrid, 0);
    if (n) {
        return n->m_object;
    }
    m_iterationGrid = m_smallRegionGrid;
    n = m_iter.Start(m_smallRegionGrid, 0);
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
        n = m_iter.Start(m_largeRegionGrid, 0);
        if (n) {
            return n->m_object;
        }
    }
    if (m_iterationGrid == m_largeRegionGrid) {
        m_iterationGrid = m_smallRegionGrid;
        n = m_iter.Start(m_smallRegionGrid, 0);
        if (n) {
            return n->m_object;
        }
    }
    m_iterationGrid = NULL;
    return NULL;
}

RVA_COMPGEN(0x00168bf0, 0x1e, ??_GCWwdGrid@@UAEPAXI@Z)
RVA_COMPGEN(0x00168c10, 0x46, ??1CWwdGrid@@UAE@XZ)
