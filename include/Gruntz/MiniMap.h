#ifndef GRUNTZ_GRUNTZ_MINIMAP_H
#define GRUNTZ_GRUNTZ_MINIMAP_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/LevelArea.h>
#include <Ints.h>

class CGruntzMgr;
class CGruntMgr;
class CGruntzMapMgr;
class CWap;
class CDDSurface;
class CVirtPage;

GZ_ENUM_CONST_BEGIN(MinimapTileColor)
    MINIMAP_TILE_COLOR_COUNT = 0x1f4
GZ_ENUM_CONST_END(MinimapTileColor)

GZ_ENUM_CONST_BEGIN(MinimapLayout)
    MINIMAP_COMBAT_BLINK_PHASE_MS = 50,
    MINIMAP_MAX_CELL_SCALE = 3,
    MINIMAP_SNAP_MARGIN_PX = 32,
    MINIMAP_BORDER_COLOR_16 = 0xffff
GZ_ENUM_CONST_END(MinimapLayout)

class CMiniMap {
public:
    CMiniMap();

    i32 Init(CGruntzMgr* gameMgr, i32 refreshIntervalMs);

    void Term();

private:
    void RemoveSurface();

private:
    i32 CreateSurface();

public:
    i32 Update(i32 elapsedMs, b32 forceRefresh);

    i32 Draw(CVirtPage* target, RECT* bounds);

    void DrawBorderRaw(RECT* rect, char* pixels, i32 color);

    void DrawBorder(RECT* rect, CVirtPage* target, i32 color);

    i32 SetTileSetColors(i32 area);

private:
    i32 SetTileSet1Colors();

private:
    i32 SetTileSet2Colors();

private:
    i32 SetTileSet3Colors();

private:
    i32 SetTileSet4Colors();

private:
    i32 SetTileSet5Colors();

private:
    i32 SetTileSet6Colors();

private:
    i32 SetTileSet7Colors();

private:
    i32 SetTileSet8Colors();

public:
    void SetTileColors(unsigned long x1, unsigned long x2, u16 color);
    void GetTileColor(i32 tileId, u16& color);

    i32 OnLButtonDown(u16 unusedFlags, i32 cursorX, i32 cursorY);

    i32 OnLButtonUp(u16 unusedFlags, i32 unusedX, i32 unusedY);

    i32 OnRButtonDown(u16 unusedFlags, i32 unusedX, i32 unusedY);

    i32 OnRButtonUp(u16 unusedFlags, i32 cursorX, i32 cursorY);

    i32 OnMouseMove(u16 unusedFlags, i32 cursorX, i32 cursorY);

    i32 ScreenPointToCell(i32 cursorX, i32 cursorY, i32* outCell, i32 snapMargin);

    CGruntzMgr* m_gameMgr;
    CGruntMgr* m_triggerMgr;
    CGruntzMapMgr* m_mapMgr;
    CWap* m_world;
    CDDSurface* m_surface;
    // @identity-TODO: unaccessed span required by m_boundsRect's retail offset;
    // Init clears m_boundsRect and m_drawRect without accessing this storage.
    char m_pad14[0x10];
    RECT m_boundsRect;
    RECT m_drawRect;
    i32 m_cellScale;
    b32 m_panActive;
    u16 m_tileColors[MINIMAP_TILE_COLOR_COUNT];
    i32 m_refreshInterval;
    i32 m_refreshRemaining;
};

inline CMiniMap::CMiniMap() {
    m_gameMgr = NULL;
    m_triggerMgr = NULL;
    m_mapMgr = NULL;
    m_world = NULL;
    m_surface = NULL;
    m_panActive = false;
    m_refreshInterval = 0;
    m_refreshRemaining = 0;
}

static inline void SetTileColor(u16* colors, u32 tile, u16 color) {
    colors[tile] = color;
}

#endif
