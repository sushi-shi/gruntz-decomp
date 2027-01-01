#ifndef SRC_GRUNTZ_MAPMGR_H
#define SRC_GRUNTZ_MAPMGR_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/TileCollisionKind.h>
#include <Ints.h>

struct BrickzCell;
struct BrickzCellNode;
struct PATHNODE;
class CWap;
struct tagRECT;

class CArchiver;

GZ_ENUM_CONST_BEGIN(PathCost)
    PATH_COST_STRAIGHT = 2,
    PATH_COST_DIAGONAL = 3
GZ_ENUM_CONST_END(PathCost)

GZ_ENUM_CONST_BEGIN(PathNodeCount)
    PATH_NODES_PER_CELL = 5
GZ_ENUM_CONST_END(PathNodeCount)

class CPathList {
public:
    CPathList();
    ~CPathList();
    b32 Init(unsigned long count);
    void Term();
    inline PATHNODE* Pop();
    inline void Push(PATHNODE* node);

    PATHNODE* m_freeList;
    PATHNODE* m_storage;
    u32 m_count;
};

class CClosedList {
public:
    CClosedList();
    ~CClosedList();
    b32 Init(unsigned long count);
    void Term();
    inline BrickzCellNode* Pop();
    inline void Push(BrickzCellNode* node);

    BrickzCellNode* m_storage;
    BrickzCellNode* m_freeList;
    u32 m_count;
};

class CGruntzMgr;
class CMapMgr {
public:
    CMapMgr();
    ~CMapMgr();

    virtual void Term();
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload);
    virtual b32 Save(CArchiver* ar);
    virtual b32 Load(CArchiver* ar);

    virtual b32 FindPath(
        i32 startX,
        i32 startY,
        i32 goalX,
        i32 goalY,
        CPtrList* outPath,
        i32 blockedMask,
        i32 diagonalMask,
        i32 passableMask
    );
    virtual b32 IsCellClear(i32 x, i32 y);

    u32 GetWidth() const {
        return m_width;
    }
    b32 IsValidTile(i32 x, i32 y) const {
        return static_cast<u32>(x) < GetWidth() && static_cast<u32>(y) < GetHeight();
    }
    b32 IsValidTile(CPoint tile) const {
        return static_cast<u32>(tile.x) < m_width && static_cast<u32>(tile.y) < m_height;
    }
    u32 GetHeight() const {
        return m_height;
    }

    const RECT& GetSearchBounds() const {
        return m_bounds;
    }

    void SetClipRect(const tagRECT* r);
    inline b32 InSearchBounds(i32 x, i32 y) const;
    void ComputeCellFlags(i32 x, i32 y, i32 tileId);
    b32 Init(unsigned long width, unsigned long height, void (*callback)());
    b32 FindPathWithEndpointOverrides(
        i32 startX,
        i32 startY,
        i32 goalX,
        i32 goalY,
        CPtrList* outPath,
        b32 clearEndpointFlags,
        i32 blockedMask,
        i32 passableMask
    );
    b32 FindPathWithEndpointOverrides(
        const CPoint& start,
        const CPoint& goal,
        CPtrList* outPath,
        b32 clearEndpointFlags,
        i32 blockedMask,
        i32 passableMask
    ) {
        return FindPathWithEndpointOverrides(
            start.x,
            start.y,
            goal.x,
            goal.y,
            outPath,
            clearEndpointFlags,
            blockedMask,
            passableMask
        );
    }
    b32 UpdateDiagonals(CGruntzMgr* unused);

    i32 CellFlagsAt(i32 x, i32 y);
    i32& CellFlagsAtUnchecked(i32 x, i32 y);
    BrickzCell CellAt(i32 x, i32 y);
    BrickzCell& CellAtUnchecked(i32 x, i32 y);
    b32 IsClaimCandidate(i32 x, i32 y) const;
    TileCollisionKind CellTypeAt(i32 x, i32 y) const;
    i32 TileIdAt(u32 x, u32 y) const;
    i32 ObjectIdAt(u32 x, u32 y) const;
    void SetObjectIdAt(u32 x, u32 y, i32 objectId);
    void SetCellFlags(u32 x, u32 y, i32 flags);
    void ClearCellFlags(u32 x, u32 y, i32 flags);
    b32 CanStepBetween(
        i32 sourceX,
        i32 sourceY,
        i32 targetX,
        i32 targetY,
        i32 blockedMask,
        i32 passableMask
    ) const;

protected:
    b32 ExpandNeighbor(PATHNODE* node, i32 dx, i32 dy, i32 cost, b32 diagonal);
    b32 PushOpen(PATHNODE* node);
    PATHNODE* PopOpen();
    void AddToClosed(PATHNODE* node);
    PATHNODE* GetOpenNode(i32 col, i32 row);
    PATHNODE* GetClosedNode(i32 col, i32 row);
    void DeleteOpen();
    void DeleteClosed();
    void RemoveFromOpen(PATHNODE* node);
    void RemoveFromClosed(PATHNODE* node, b32 recycleNode);

public:
    BrickzCell* m_cellPool;
    BrickzCell** m_rows;
    u32 m_width;
    u32 m_height;
    u32 m_cellCount;
    PATHNODE* m_openList;
    // @identity-TODO: initialized and reset to zero; path searches never read it.
    i32 m_unused;
    CPoint m_start;
    CPoint m_goal;

    CPathList m_pathList;
    CClosedList m_closedList;
    void (*m_doneCallback)();
    i32 m_edgeMask;
    i32 m_blockedMask;
    i32 m_passableMask;
    i32 m_diagonalMask;
    b32 m_dirty;

    RECT m_bounds;
    i32 m_gridW;
    i32 m_gridH;
    CWap* m_world;
};

#endif // SRC_GRUNTZ_MAPMGR_H
