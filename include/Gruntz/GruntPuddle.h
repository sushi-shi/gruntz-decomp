#ifndef GRUNTZ_GRUNTZ_CGRUNTPUDDLE_H
#define GRUNTZ_GRUNTZ_CGRUNTPUDDLE_H

#include <rva.h>

#include <Gruntz/ActReg.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>

class CArchiver;

class CGruntPuddle : public CUserLogic, public CWapX {
public:
    static void BuildStateMap();
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;
    RVA(0x00010cc0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_GRUNTPUDDLE;
    }

public:
    CGruntPuddle() {}
    CGruntPuddle(CDynamic* obj);

    i32 GetPlayerIndex() const {
        return m_playerIndex;
    }

    i32 GetColorIndex() const {
        return m_colorIndex;
    }

    Coord GetTile() const {
        return m_tile;
    }
    i32 GetTileX() const {
        return m_tile.m_x;
    }
    i32 GetTileY() const {
        return m_tile.m_y;
    }
    b32 IsPending() const {
        return m_pending;
    }
    i32 GetGaugePoints() const {
        return m_gaugePoints;
    }

    i32 Wait();
    b32 Init(i32 playerIndex, i32 colorIndex, b32 animatePlacement, i32 gaugePoints);
    i32 Idle();
    void SetBute(char* key);

    virtual void ProcessState(u32 id) OVERRIDE;
    static CActReg m_stateMap;

    Coord m_tile;
    b32 m_pending;

    b32 m_placed;
    i32 m_gaugePoints;
    i32 m_playerIndex;

    i32 m_colorIndex;
};

i32 IsPuddleAt(i32 col, i32 row);

#endif // GRUNTZ_GRUNTZ_CGRUNTPUDDLE_H
