#ifndef GRUNTZ_CGRUNTZMAPMGR_H
#define GRUNTZ_CGRUNTZMAPMGR_H

#include <rva.h>

#include <Gruntz/Brickz.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapMgr.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>

class CArchiver;
class CGruntzMgr;

class CGruntzMapMgr : public CMapMgr {
public:
    ~CGruntzMapMgr();

    virtual void Term() OVERRIDE;
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) OVERRIDE;

    b32 Init(unsigned long width, unsigned long height);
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
    b32 IsDirectPath(i32 x0, i32 y0, i32 x1, i32 y1);

    inline i32 OccupantAt(u32 x, u32 y) const;
    inline void ReleaseCellOccupancy(i32 tileX, i32 tileY);
    inline void AcquireCellOccupancy(i32 tileX, i32 tileY, i32 playerIndex, i32 unitIndex);
    inline SIZE
    GetGridSize() const;
    inline void RecycleCells();

    CPtrArray m_exitCells;
    i32 m_unusedSaved;
};

inline SIZE
CGruntzMapMgr::GetGridSize() const {
    SIZE
    size;
    size.cx = m_width;
    size.cy = m_height;
    return size;
}

inline i32 CGruntzMapMgr::OccupantAt(u32 x, u32 y) const {
    if (x < m_width && y < m_height) {
        return m_rows[y][x].m_occupantId;
    }
    return GRUNT_IDENTITY_NONE;
}

inline void CGruntzMapMgr::ReleaseCellOccupancy(i32 tileX, i32 tileY) {
    CellFlagsAtUnchecked(tileX, tileY) &= ~IDX(CELL_FLAG_OCCUPIED);
    m_rows[tileY][tileX].m_occupantId = GRUNT_IDENTITY_NONE;
}

inline void
CGruntzMapMgr::AcquireCellOccupancy(i32 tileX, i32 tileY, i32 playerIndex, i32 unitIndex) {
    CellFlagsAtUnchecked(tileX, tileY) |= IDX(CELL_FLAG_OCCUPIED);
    m_rows[tileY][tileX].m_occupantId = (playerIndex << GRUNT_IDENTITY_PLAYER_SHIFT) | unitIndex;
}

inline void CGruntzMapMgr::RecycleCells() {
    for (i32 i = 0; i < m_exitCells.GetSize(); i++) {
        CPoint* elem = static_cast<CPoint*>(m_exitCells.GetAt(i));
        if (elem != NULL) {
            g_coordPool.Push(elem);
        }
    }
    m_exitCells.RemoveAll();
}

RVA(0x00085480, 0x52)
inline void CGruntzMapMgr::Term() {
    RecycleCells();
    CMapMgr::Term();
}

RVA(0x00085d10, 0xa7)
inline CGruntzMapMgr::~CGruntzMapMgr() {
    Term();
}

#endif // GRUNTZ_CGRUNTZMAPMGR_H
