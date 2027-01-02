#include <Wap/StdAfx.h>

#include <rva.h>

#include <Wap/WwdGrid.h>

#include <Wap/WwdGridIter.h>
#include <Wwd/ObjectActivationGrid.h>

#include <math.h>
#include <string.h>

RVA(0x001915c0, 0x15d)
b32 CWwdGrid::Setup(RECT rect, SIZE cell) {
    m_count = 0;
    // Retail bug: the bounds are kept before the rectangle is put in order, so for one that is
    // turned round Add counts the cells from the wrong corner. This should follow the exchanges
    // below.
    m_bounds = rect;
    if (rect.right < rect.left) {
        i32 t = rect.left;
        rect.left = rect.right;
        rect.right = t;
    }
    if (rect.bottom < rect.top) {
        i32 t = rect.top;
        rect.top = rect.bottom;
        rect.bottom = t;
    }
    m_width = rect.right - rect.left;
    m_height = rect.bottom - rect.top;
    m_cellWidthShift = static_cast<i32>(log(cell.cx) / log(2.0));
    m_cellHeightShift = static_cast<i32>(log(cell.cy) / log(2.0));
    m_cellWidth = static_cast<i32>(pow(2.0, m_cellWidthShift));
    m_cellHeight = static_cast<i32>(pow(2.0, m_cellHeightShift));
    m_cols = m_width / m_cellWidth + 1;
    m_rows = m_height / m_cellHeight + 1;
    m_cellCount = m_rows * m_cols;
    m_buckets = new BucketHead[m_cellCount];
    if (m_buckets == NULL) {
        return false;
    }
    m_allocated = true;
    return true;
}
RVA_COMPGEN(0x00191720, 0x50, ??_E?$CLTList@UWwdRegion@@@@QAEPAXI@Z)

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00191770, 0x8d)
b32 CWwdGrid::Setup(RECT rect) {
    SIZE
    cell;
    if (rect.right > rect.left) {
        cell.cx = (rect.right - rect.left) / 10;
    } else {
        cell.cx = (rect.left - rect.right) / 10;
    }
    if (rect.bottom > rect.top) {
        cell.cy = (rect.bottom - rect.top) / 10;
    } else {
        cell.cy = (rect.top - rect.bottom) / 10;
    }
    return Setup(rect, cell);
}

RVA(0x00191800, 0x39)
void CWwdGrid::FreeBuckets() {
    if (m_allocated) {

        delete[] m_buckets;
        m_allocated = false;
    }
}

RVA(0x00191840, 0x48)
b32 CWwdGrid::Add(WwdRegion* r) {
    i32 row = (r->m_position.y - m_bounds.top) >> m_cellHeightShift;
    i32 column = (r->m_position.x - m_bounds.left) >> m_cellWidthShift;
    BucketHead* bucket = m_buckets + (row * m_cols + column);
    r->m_bucket = bucket;
    bucket->InsertFirst(r);
    ++m_count;
    return true;
}

RVA(0x00191890, 0x24)
void CWwdGrid::Remove(WwdRegion* r) {
    r->m_bucket->Delete(r);
    r->m_bucket = NULL;
    --m_count;
}

RVA(0x001918c0, 0x1a2)
i32 CWwdGrid::Query(RECT q, b32 doRemove) {
    i32 fired = 0;
    RECT_RETURN_IF_DISJOINT(q, m_bounds, 0)
    RECT_CLAMP_COMPONENTS(q, m_bounds)
    RECT cell;
    cell.top = (q.top - m_bounds.top) >> m_cellHeightShift;
    cell.left = (q.left - m_bounds.left) >> m_cellWidthShift;
    cell.bottom = (q.bottom - m_bounds.top) >> m_cellHeightShift;
    cell.right = (q.right - m_bounds.left) >> m_cellWidthShift;
    i32 base = cell.top * m_cols + cell.left;
    for (i32 y = cell.top; y <= cell.bottom; y++) {
        i32 idx = base;
        for (i32 x = cell.left; x <= cell.right; x++) {
            WwdRegion* r = static_cast<WwdRegion*>(m_buckets[idx].GetFirst());
            while (r) {
                WwdRegion* next = static_cast<WwdRegion*>(r->Next());
                if (r->IsInside(q)) {
                    if (doRemove) {
                        m_buckets[idx].Delete(r);
                        r->m_bucket = NULL;
                        --m_count;
                    }
                    OnFound(r);
                    ++fired;
                }
                r = next;
            }
            idx++;
        }
        base += m_cols;
    }
    return fired;
}

RVA(0x00191a70, 0x57)
i32 CWwdGrid::Clear() {
    i32 nonEmpty = 0;
    for (i32 i = 0; i < m_cellCount; ++i) {
        WwdRegion* r = static_cast<WwdRegion*>(m_buckets[i].GetFirst());
        while (r) {
            m_buckets[i].Delete(r);
            r->m_bucket = NULL;
            ++nonEmpty;
            r = static_cast<WwdRegion*>(m_buckets[i].GetFirst());
        }
    }
    m_count = 0;
    return nonEmpty;
}

RVA(0x00191ad0, 0x34)
WwdRegion* CWwdGridIter::Start(CWwdGrid* grid, b32 remove) {
    return Init(grid, grid->m_bounds, remove);
}

RVA(0x00191b10, 0x111)
WwdRegion* CWwdGridIter::Init(CWwdGrid* grid, RECT rect, b32 remove) {
    m_grid = grid;
    m_rect = rect;
    m_remove = remove;
    RECT_RETURN_IF_DISJOINT(m_rect, grid->m_bounds, NULL)
    RECT_CLAMP_COMPONENTS(m_rect, grid->m_bounds)
    m_firstRow = (m_rect.top - grid->m_bounds.top) >> grid->m_cellHeightShift;
    m_firstColumn = (m_rect.left - grid->m_bounds.left) >> grid->m_cellWidthShift;
    m_lastRow = (m_rect.bottom - grid->m_bounds.top) >> grid->m_cellHeightShift;
    m_lastColumn = (m_rect.right - grid->m_bounds.left) >> grid->m_cellWidthShift;
    m_rowStartBucketIndex = m_firstRow * grid->m_cols + m_firstColumn;
    m_row = m_firstRow;
    m_column = m_firstColumn;
    m_bucketIndex = m_rowStartBucketIndex;
    m_next = static_cast<WwdRegion*>(grid->m_buckets[m_bucketIndex].GetFirst());
    return GetNext();
}

RVA(0x00191c30, 0xcc)
WwdRegion* CWwdGridIter::GetNext() {
    for (;;) {
        m_cur = m_next;
        while (m_cur == NULL) {
            if (m_column < m_lastColumn) {
                ++m_bucketIndex;
                ++m_column;
            } else {
                if (m_row >= m_lastRow) {
                    return NULL;
                }
                m_rowStartBucketIndex += m_grid->m_cols;
                m_bucketIndex = m_rowStartBucketIndex;
                m_column = m_firstColumn;
                ++m_row;
            }
            m_cur = static_cast<WwdRegion*>(m_grid->m_buckets[m_bucketIndex].GetFirst());
        }
        while (m_cur != NULL) {
            m_next = static_cast<WwdRegion*>(m_cur->Next());
            if (!m_cur->IsInside(m_rect)) {
                // Retail bug: m_cur stays where it is, so a region outside the rectangle
                // would be tested forever instead of skipped. Nothing reaches this.
                continue;
            }
            if (m_remove) {
                m_grid->m_buckets[m_bucketIndex].Delete(m_cur);
                m_cur->m_bucket = NULL;
                --m_grid->m_count;
            }
            return m_cur;
        }
    }
}

RVA_COMPGEN(0x00191d00, 0x10, ??0?$CLTList@UWwdRegion@@@@QAE@XZ)
RVA_COMPGEN(0x00191d10, 0x1, ??1?$CLTList@UWwdRegion@@@@QAE@XZ)
