#ifndef GRUNTZ_WWDGRIDITER_H
#define GRUNTZ_WWDGRIDITER_H

#include <rva.h>

#include <Ints.h>
#include <Lith/TypedList.h>
#include <Wap32/Object.h>

#include <stddef.h>

class CWwdGrid;
struct WwdRegion;
typedef CLTList<WwdRegion> BucketHead;
struct WwdGridNode;

struct WwdGridNode : CBaseListItem {
    WwdGridNode();
    ~WwdGridNode() {}

    b32 IsInside(const RECT& rect) const {
        return m_position.x >= rect.left && m_position.y >= rect.top && m_position.x <= rect.right
               && m_position.y <= rect.bottom;
    }

    // @identity-TODO: node construction and region seeding zero this word;
    // grid traversal only consumes the bucket and coordinate members.
    i32 m_reserved08;
    BucketHead* m_bucket;
    CPoint m_position;
};

struct WwdRegion : WwdGridNode {
    WwdRegion();

    void SetObject(class CDynamic* object) {
        m_object = object;
    }

    class CDynamic* m_object;
};

class CWwdGridIter : public CObject {
public:
    CWwdGridIter();
    virtual ~CWwdGridIter() OVERRIDE {}
    WwdRegion* Start(CWwdGrid* grid, b32 remove);
    WwdRegion* Init(CWwdGrid* grid, RECT rect, b32 remove);
    WwdRegion* GetNext();

    CWwdGrid* m_grid;
    WwdRegion* m_cur;
    WwdRegion* m_next;
    RECT m_rect;
    i32 m_firstColumn;
    i32 m_firstRow;
    i32 m_lastColumn;
    i32 m_lastRow;
    i32 m_bucketIndex;
    i32 m_column;
    i32 m_row;
    i32 m_rowStartBucketIndex;
    b32 m_remove;
};

inline CWwdGridIter::CWwdGridIter() {
    m_grid = NULL;
    m_cur = NULL;
}

#define RECT_CLAMP_COMPONENTS(rect, bounds)                                                        \
    if ((rect).left < (bounds).left) {                                                             \
        (rect).left = (bounds).left;                                                               \
    }                                                                                              \
    if ((rect).right > (bounds).right) {                                                           \
        (rect).right = (bounds).right;                                                             \
    }                                                                                              \
    if ((rect).top < (bounds).top) {                                                               \
        (rect).top = (bounds).top;                                                                 \
    }                                                                                              \
    if ((rect).bottom > (bounds).bottom) {                                                         \
        (rect).bottom = (bounds).bottom;                                                           \
    }
#define RECT_RETURN_IF_DISJOINT(rect, bounds, result)                                              \
    if ((rect).left > (bounds).right) {                                                            \
        return result;                                                                             \
    }                                                                                              \
    if ((rect).right < (bounds).left) {                                                            \
        return result;                                                                             \
    }                                                                                              \
    if ((rect).top > (bounds).bottom) {                                                            \
        return result;                                                                             \
    }                                                                                              \
    if ((rect).bottom < (bounds).top) {                                                            \
        return result;                                                                             \
    }

#endif // GRUNTZ_WWDGRIDITER_H
