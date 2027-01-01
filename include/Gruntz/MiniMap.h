#ifndef GRUNTZ_GRUNTZ_MINIMAP_H
#define GRUNTZ_GRUNTZ_MINIMAP_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/LevelArea.h>
#include <Ints.h>

class CGruntzMgr;
class CGruntMgr;
class CGruntzMapMgr;
class CWap;
class CDirectDrawSurface;
class CVirtPage;

GZ_ENUM_CONST_BEGIN(MinimapTileColor)
    MINIMAP_TILE_COLOR_COUNT = 500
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

    b32 Init(CGruntzMgr* gameMgr, unsigned long refreshIntervalMs);
    void Term();

    b32 Update(i32 elapsedMs, b32 forceRefresh);
    b32 Draw(CVirtPage* target, RECT* bounds);
    void DrawBorder(RECT* rect, CVirtPage* target, u16 color);

    b32 SetTileSetColors(i32 area);
    void SetTileColor(unsigned long tile, u16 color) {
        m_tileColors[tile] = color;
    }
    RVA(0x000a4840, 0x32)
    void SetTileColors(unsigned long x1, unsigned long x2, u16 color) {
        if (x1 <= x2) {
            for (; x1 <= x2; x1++) {
                m_tileColors[x1] = color;
            }
        }
    }
    void GetTileColor(i32 tileId, u16& color) {
        if (static_cast<u32>(tileId) >= MINIMAP_TILE_COLOR_COUNT) {
            color = 0;
        } else {
            color = m_tileColors[tileId];
        }
    }

    b32 OnLButtonDown(u16 unusedFlags, i32 cursorX, i32 cursorY);
    b32 OnLButtonUp(u16 unusedFlags, i32 unusedX, i32 unusedY);
    b32 OnRButtonDown(u16 unusedFlags, i32 unusedX, i32 unusedY);
    b32 OnRButtonUp(u16 unusedFlags, i32 cursorX, i32 cursorY);
    b32 OnMouseMove(u16 unusedFlags, i32 cursorX, i32 cursorY);
    b32 ScreenPointToCell(i32 cursorX, i32 cursorY, CPoint* cell, i32 snapMargin);

private:
    b32 CreateSurface();
    void RemoveSurface();
    void DrawRect(RECT* rect, unsigned char* pixels, u16 color);

    b32 SetTileSet1Colors();
    b32 SetTileSet2Colors();
    b32 SetTileSet3Colors();
    b32 SetTileSet4Colors();
    b32 SetTileSet5Colors();
    b32 SetTileSet6Colors();
    b32 SetTileSet7Colors();
    b32 SetTileSet8Colors();

public:
    CGruntzMgr* m_gameMgr;
    CGruntMgr* m_gruntMgr;
    CGruntzMapMgr* m_mapMgr;
    CWap* m_world;
    CDirectDrawSurface* m_surface;
    // @identity-TODO: no function of the class touches these sixteen bytes.
    char m_unused[16];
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
    m_gruntMgr = NULL;
    m_mapMgr = NULL;
    m_world = NULL;
    m_surface = NULL;
    m_panActive = false;
    m_refreshInterval = 0;
    m_refreshRemaining = 0;
}

#endif
