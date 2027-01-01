#ifndef GRUNTZ_CGRUNTZMAPMGR_H
#define GRUNTZ_CGRUNTZMAPMGR_H

#include <rva.h>

#include <Gruntz/Brickz.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapMgr.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>

class CArchiver;

class CGruntzMapMgr : public CMapMgr {
public:
    ~CGruntzMapMgr();

    virtual void Term() OVERRIDE;
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) OVERRIDE;

    b32 Init(unsigned long width, unsigned long height);
    b32 IsDirectPath(i32 x0, i32 y0, i32 x1, i32 y1);

    inline i32 TileIdAt(u32 x, u32 y) const;
    inline i32 OccupantAt(u32 x, u32 y) const;
    inline void ReleaseCellOccupancy(i32 tileX, i32 tileY);
    inline void AcquireCellOccupancy(i32 tileX, i32 tileY, i32 playerIndex, i32 unitIndex);
    inline SIZE
    GetGridSize() const;
    inline void RecycleCells();

    CPtrArray m_exitCells;
    // @identity-TODO: Init zeroes this word and Archive
    // streams it; cell lookup and occupancy operations never consume it.
    i32 m_unusedSaved;
};

inline void CGruntzMapMgr::RecycleCells() {
    for (i32 i = 0; i < m_exitCells.GetSize(); i++) {
        Coord* elem = static_cast<Coord*>(m_exitCells.GetAt(i));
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
