#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/MiniMap.h>

#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/PixelShift.h>
#include <Globals.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/FrameCountdown.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntIdentity.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LevelArea.h>
#include <Gruntz/MapCellInline.h>
#include <Gruntz/Play.h>
#include <Gruntz/SpriteRefTable.h>
#include <Gruntz/SpriteTeamColorVariant.h>
#include <Pix16.h>
#include <RectMacros.h>
#include <Wap32/TileGeometry.h>

#include <ddraw.h>

RVA(0x000a32c0, 0x72)
b32 CMiniMap::Init(CGruntzMgr* gameMgr, unsigned long refreshIntervalMs) {
    if (gameMgr == NULL) {
        return false;
    }
    m_gameMgr = gameMgr;
    m_gruntMgr = gameMgr->GetTriggerMgr();
    m_mapMgr = gameMgr->GetMapMgr();
    m_world = gameMgr->World();
    m_refreshInterval = refreshIntervalMs;
    m_cellScale = 1;
    m_refreshRemaining = 0;
    if (!CreateSurface()) {
        return false;
    }
    SET_RECT_COMPONENTS(m_drawRect, 0, 0, 0, 0);
    SET_RECT_COMPONENTS(m_boundsRect, 0, 0, 0, 0);
    return true;
}

RVA(0x000a3360, 0x29)
void CMiniMap::Term() {
    RemoveSurface();
    m_gameMgr = NULL;
    m_gruntMgr = NULL;
    m_mapMgr = NULL;
    m_world = NULL;
    m_surface = NULL;
    m_panActive = false;
    m_refreshInterval = 0;
    m_refreshRemaining = 0;
}

RVA(0x000a33a0, 0x23)
void CMiniMap::RemoveSurface() {
    if (m_world != NULL && m_surface != NULL) {
        m_world->GetDeviceManager()->RemoveSurface(m_surface);
        m_surface = NULL;
    }
}

RVA(0x000a33e0, 0x55)
b32 CMiniMap::CreateSurface() {
    if (m_mapMgr == NULL) {
        return false;
    }
    if (m_world == NULL) {
        return false;
    }
    RemoveSurface();
    CGruntzMapMgr* mapMgr = m_mapMgr;
    CWap* world = m_world;

    SIZE
    size = mapMgr->GetGridSize();
    m_surface =
        world->GetDeviceManager()->CreateOffscreenSurface(size.cx, size.cy, BPP_UNSET, 0, -1);
    if (m_surface == NULL) {
        return false;
    }
    m_surface->Clear(0);
    return true;
}

inline void CMiniMap::GetTileColor(i32 tileId, u16& color) {
    if (static_cast<u32>(tileId) >= MINIMAP_TILE_COLOR_COUNT) {
        color = 0;
    } else {
        color = m_tileColors[tileId];
    }
}

// @early-stop
RVA(0x000a3460, 0x2f3)
b32 CMiniMap::Update(i32 elapsedMs, b32 forceRefresh) {
    if (!forceRefresh) {
        CountDown(m_refreshRemaining, static_cast<u32>(elapsedMs));
        if (m_refreshRemaining != 0) {
            return true;
        }
        m_refreshRemaining = m_refreshInterval;
    }
    m_refreshRemaining = m_refreshInterval;
    if (m_surface == NULL) {
        if (!CreateSurface()) {
            return false;
        }
    }
    if (m_surface->GetWidth() != static_cast<i32>(m_mapMgr->GetWidth())
        || m_surface->GetHeight() != static_cast<i32>(m_mapMgr->GetHeight())) {
        if (!CreateSurface()) {
            return false;
        }
    }
    char* pixels = static_cast<char*>(m_surface->Lock(NULL));
    if (pixels == NULL) {
        return false;
    }
    for (u32 y = 0; y < m_mapMgr->GetHeight(); y++) {
        for (u32 x = 0; x < m_mapMgr->GetWidth(); x++) {
            u16* pixel = Pix16(pixels + m_surface->PixelOffset(x, y));
            i32 occupantId = m_mapMgr->OccupantAt(x, y);
            u16 color;
            if (occupantId != -1) {
                CGrunt* grunt = m_gruntMgr->UnitAt(
                    GruntIdentity::UnpackPlayerIndex(occupantId),
                    GruntIdentity::UnpackUnitIndex(occupantId)
                );
                if (grunt == NULL) {
                    continue;
                }
                SpriteTeamColorVariant teamColor = SPRITE_TEAM_COLOR_PRIMARY;
                if (grunt->IsSelected()) {
                    teamColor = SPRITE_TEAM_COLOR_SECONDARY;
                }
                if (!grunt->IsCombatTimeoutExpired() && grunt->GetPlayerIndex() == g_curPlayer) {
                    if (static_cast<u32>(g_period100CountdownMs) < MINIMAP_COMBAT_BLINK_PHASE_MS) {
                        GetTileColor(m_mapMgr->TileIdAt(x, y), color);
                        *pixel = color;
                    } else {
                        m_gameMgr->GruntPalettes()->GetToolColor(
                            IDX(grunt->GetColorIndex()),
                            SPRITE_TEAM_COLOR_SECONDARY,
                            color
                        );
                        *pixel = color;
                    }
                } else {
                    m_gameMgr->GruntPalettes()
                        ->GetToolColor(IDX(grunt->GetColorIndex()), teamColor, color);
                    *pixel = color;
                }
            } else {
                GetTileColor(m_mapMgr->TileIdAt(x, y), color);
                *pixel = color;
            }
        }
    }
    m_surface->Unlock();
    return true;
}

RVA(0x000a3820, 0x18e)
b32 CMiniMap::Draw(CVirtPage* target, RECT* bounds) {
    if (m_surface == NULL) {
        return false;
    }
    m_boundsRect = *bounds;
    i32 width = bounds->right - bounds->left + 1;
    i32 height = bounds->bottom - bounds->top + 1;
    i32 centerX = bounds->left + (bounds->right - bounds->left + 1) / 2;
    i32 centerY = bounds->top + (bounds->bottom - bounds->top + 1) / 2;
    i32 scaleX = width / m_surface->GetWidth();
    i32 scaleY = height / m_surface->GetHeight();
    i32 scale = min(scaleX, scaleY);
    m_cellScale = min(MINIMAP_MAX_CELL_SCALE, scale);
    i32 drawLeft = centerX - m_surface->GetWidth() * m_cellScale / 2;
    i32 drawTop = centerY - m_surface->GetHeight() * m_cellScale / 2;
    SET_RECT_COMPONENTS(
        m_drawRect,
        drawLeft,
        drawTop,
        m_surface->GetWidth() * m_cellScale + drawLeft,
        m_surface->GetHeight() * m_cellScale + drawTop
    );
    if (target->GetSurface()->BltEx(&m_drawRect, m_surface, NULL, DDBLT_WAIT, NULL) != DD_OK) {
        return false;
    }

    RECT* vr = m_world->GetLevel()->m_mainPlane->GetPlaneViewRect();
    RECT box;
    SET_RECT_COMPONENTS(
        box,
        vr->left >> TILE_SHIFT_PX,
        vr->top >> TILE_SHIFT_PX,
        vr->right >> TILE_SHIFT_PX,
        vr->bottom >> TILE_SHIFT_PX
    );
    if (m_cellScale != 1) {
        box.left *= m_cellScale;
        box.top *= m_cellScale;
        box.right *= m_cellScale;
        box.bottom *= m_cellScale;
        box.right += m_cellScale - 1;
        box.bottom += m_cellScale - 1;
    }
    box.left += m_drawRect.left;
    box.right += m_drawRect.left;
    box.top += m_drawRect.top;
    box.bottom += m_drawRect.top;
    DrawBorder(&box, target, MINIMAP_BORDER_COLOR_16);
    return true;
}

// @early-stop
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000a3a20, 0xe2)
void CMiniMap::DrawBorderRaw(RECT* rect, char* pixels, u16 color) {
    i32 width = rect->right - rect->left + 1;

    u16* topPixels = Pix16(pixels + m_surface->PixelOffset(rect->left, rect->top));
    for (i32 topX = 0; topX < width; topX++) {
        topPixels[topX] = color;
    }

    u16* bottomPixels = Pix16(pixels + m_surface->PixelOffset(rect->left, rect->bottom));
    for (i32 bottomX = 0; bottomX < width; bottomX++) {
        bottomPixels[bottomX] = color;
    }

    i32 height = rect->bottom - rect->top + 1;
    i32 leftOffset = m_surface->PixelOffset(rect->left, rect->top);
    i32 rightOffset = m_surface->PixelOffset(rect->right, rect->top);
    i32 rowStride = m_surface->GetDescription().lPitch;

    if (height > 0) {
        char* leftPixel = pixels + leftOffset;
        char* rightPixel = pixels + rightOffset;
        i32 rowsRemaining = height;
        while (rowsRemaining != 0) {
            *Pix16(leftPixel) = color;
            leftPixel += rowStride;
            *Pix16(rightPixel) = color;
            rightPixel += rowStride;
            rowsRemaining--;
        }
    }
}

RVA(0x000a3b50, 0xfa)
void CMiniMap::DrawBorder(RECT* rect, CVirtPage* target, u16 color) {
    CDDSurface* surface = target->GetSurface();
    char* pixels = static_cast<char*>(surface->Lock(NULL));
    if (pixels == NULL) {
        return;
    }
    i32 width = rect->right - rect->left + 1;

    u16* topPixels = Pix16(
        pixels + rect->top * surface->m_apiDesc.lPitch + rect->left * surface->m_bytesPerPixel
    );
    for (i32 topX = 0; topX < width; topX++) {
        topPixels[topX] = color;
    }

    u16* bottomPixels = Pix16(
        pixels + rect->bottom * surface->m_apiDesc.lPitch + rect->left * surface->m_bytesPerPixel
    );
    for (i32 bottomX = 0; bottomX < width; bottomX++) {
        bottomPixels[bottomX] = color;
    }

    i32 height = rect->bottom - rect->top + 1;
    i32 leftOffset = rect->left * surface->m_bytesPerPixel + rect->top * surface->m_apiDesc.lPitch;
    i32 rightOffset =
        rect->right * surface->m_bytesPerPixel + rect->top * surface->m_apiDesc.lPitch;
    i32 rowStride = surface->m_apiDesc.lPitch;
    for (i32 y = 0; y < height; y++) {
        *Pix16(pixels + leftOffset) = color;
        *Pix16(pixels + rightOffset) = color;
        leftOffset += rowStride;
        rightOffset += rowStride;
    }

    surface->Unlock();
}

RVA(0x000a3c90, 0xe8)
b32 CMiniMap::SetTileSetColors(i32 area) {
    if (area > AREA_LAST) {
        return false;
    }
    memset(m_tileColors, 0, sizeof(m_tileColors));
    switch (area) {
        case AREA_ROCKY_ROADZ:
            if (!SetTileSet1Colors()) {
                return false;
            }
            break;
        case AREA_GRUNTZICLEZ:
            if (!SetTileSet2Colors()) {
                return false;
            }
            break;
        case AREA_TROUBLE_IN_THE_TROPICZ:
            if (!SetTileSet3Colors()) {
                return false;
            }
            break;
        case AREA_HIGH_ON_SWEETZ:
            if (!SetTileSet4Colors()) {
                return false;
            }
            break;
        case AREA_HIGH_ROLLERZ:
            if (!SetTileSet5Colors()) {
                return false;
            }
            break;
        case AREA_HONEY_I_SHRUNK_THE_GRUNTZ:
            if (!SetTileSet6Colors()) {
                return false;
            }
            break;
        case AREA_MINIATURE_MASTERZ:
            if (!SetTileSet7Colors()) {
                return false;
            }
            break;
        case AREA_GRUNTZ_IN_SPACE:
            if (!SetTileSet8Colors()) {
                return false;
            }
            break;
    }
    m_refreshRemaining = 0;
    return true;
}

RVA(0x000a3dc0, 0x85f)
b32 CMiniMap::SetTileSet1Colors() {
    u16 ground = PackRgb16(0x4f, 0x14, 0x01);
    u16 otherGround = PackRgb16(0x63, 0x37, 0x13);
    u16 wall = PackRgb16(0x5c, 0x0d, 0x06);
    u16 water = PackRgb16(0x10, 0x28, 0x71);
    u16 waterEdge = PackRgb16(0x26, 0x62, 0x71);
    u16 death = PackRgb16(0x00, 0x00, 0x00);
    u16 deathEdge = PackRgb16(0x20, 0x20, 0x20);
    u16 bridge = PackRgb16(0x78, 0x78, 0x5f);
    u16 rock = PackRgb16(0x64, 0x64, 0x64);
    u16 arrow = PackRgb16(0xff, 0xd9, 0x13);
    u16 yellowSwitch = PackRgb16(0xff, 0xd2, 0x47);
    u16 purple = PackRgb16(0xa1, 0x2b, 0xff);
    u16 blue = PackRgb16(0x45, 0x7c, 0xff);
    u16 green = PackRgb16(0x45, 0xff, 0x45);
    u16 red = PackRgb16(0xff, 0x26, 0x26);
    u16 orange = PackRgb16(0xff, 0x92, 0x2b);
    u16 blackPyramid = PackRgb16(0xd7, 0xd7, 0xd7);
    u16 timePyramid = PackRgb16(0x37, 0x37, 0x37);
    u16 brick = PackRgb16(0xb4, 0x61, 0x39);
    u16 checkpointPyramid = PackRgb16(0x37, 0x30, 0x30);
    u16 checkpointSwitch = PackRgb16(0xa0, 0xa0, 0x27);
    SetTileColors(1, 8, ground);
    SetTileColors(17, 36, ground);
    SetTileColor(90, ground);
    SetTileColors(195, 196, ground);
    SetTileColor(199, ground);
    SetTileColor(301, ground);
    SetTileColors(9, 16, otherGround);
    SetTileColor(91, otherGround);
    SetTileColors(197, 198, otherGround);
    SetTileColors(40, 73, wall);
    SetTileColors(270, 281, wall);
    SetTileColors(104, 115, deathEdge);
    SetTileColors(120, 123, deathEdge);
    SetTileColors(128, 139, deathEdge);
    SetTileColors(144, 155, waterEdge);
    SetTileColors(160, 163, waterEdge);
    SetTileColors(168, 179, waterEdge);
    SetTileColors(157, 158, water);
    SetTileColors(165, 166, water);
    SetTileColor(258, water);
    SetTileColor(264, water);
    SetTileColors(117, 118, death);
    SetTileColors(125, 126, death);
    SetTileColor(260, death);
    SetTileColor(266, death);
    SetTileColors(282, 285, bridge);
    SetTileColor(257, bridge);
    SetTileColor(259, bridge);
    SetTileColors(261, 263, bridge);
    SetTileColor(265, bridge);
    SetTileColors(77, 84, rock);
    SetTileColors(286, 294, rock);
    SetTileColors(201, 209, arrow);
    SetTileColors(221, 224, yellowSwitch);
    SetTileColors(241, 242, ground);
    SetTileColors(237, 238, purple);
    SetTileColors(255, 256, purple);
    SetTileColors(225, 228, blue);
    SetTileColors(229, 232, green);
    SetTileColors(251, 252, green);
    SetTileColors(233, 236, red);
    SetTileColors(253, 254, red);
    SetTileColors(239, 240, orange);
    SetTileColors(247, 248, orange);
    SetTileColors(217, 218, blackPyramid);
    SetTileColors(249, 250, blackPyramid);
    SetTileColors(243, 246, timePyramid);
    SetTileColors(302, 323, brick);
    SetTileColors(213, 214, checkpointPyramid);
    SetTileColors(215, 216, checkpointSwitch);
    SetTileColors(92, 95, ground);
    return true;
}

RVA(0x000a4840, 0x32)
inline void CMiniMap::SetTileColors(unsigned long x1, unsigned long x2, u16 color) {
    if (x1 > x2) {
        return;
    }
    for (; x1 <= x2; x1++) {
        m_tileColors[x1] = color;
    }
}

RVA(0x000a4890, 0x852)
b32 CMiniMap::SetTileSet2Colors() {
    u16 ground = PackRgb16(0xe0, 0xed, 0xfe);
    u16 otherGround = PackRgb16(0x89, 0x6e, 0x58);
    u16 wall = PackRgb16(0xd7, 0xe5, 0xfa);
    u16 water = PackRgb16(0x10, 0x28, 0x71);
    u16 waterEdge = PackRgb16(0x26, 0x62, 0x71);
    u16 death = PackRgb16(0x00, 0x00, 0x00);
    u16 deathEdge = PackRgb16(0x20, 0x20, 0x20);
    u16 rock = PackRgb16(0x49, 0x65, 0x84);
    u16 arrow = PackRgb16(0xff, 0xd9, 0x13);
    u16 yellowSwitch = PackRgb16(0xff, 0xd2, 0x47);
    u16 purple = PackRgb16(0xa1, 0x2b, 0xff);
    u16 blue = PackRgb16(0x45, 0x7c, 0xff);
    u16 green = PackRgb16(0x45, 0xff, 0x45);
    u16 red = PackRgb16(0xff, 0x26, 0x26);
    u16 orange = PackRgb16(0xff, 0x92, 0x2b);
    u16 blackPyramid = PackRgb16(0xd7, 0xd7, 0xd7);
    u16 timePyramid = PackRgb16(0x37, 0x37, 0x37);
    u16 brick = PackRgb16(0xb4, 0x61, 0x39);
    u16 checkpointPyramid = PackRgb16(0x37, 0x30, 0x30);
    u16 checkpointSwitch = PackRgb16(0xa0, 0xa0, 0x27);
    SetTileColors(1, 8, ground);
    SetTileColors(17, 36, ground);
    SetTileColor(90, ground);
    SetTileColors(195, 196, ground);
    SetTileColor(199, ground);
    SetTileColor(301, ground);
    SetTileColors(9, 16, otherGround);
    SetTileColor(91, otherGround);
    SetTileColors(197, 198, otherGround);
    SetTileColors(40, 73, wall);
    SetTileColors(270, 281, wall);
    SetTileColors(104, 115, deathEdge);
    SetTileColors(120, 123, deathEdge);
    SetTileColors(128, 139, deathEdge);
    SetTileColors(144, 155, waterEdge);
    SetTileColors(160, 163, waterEdge);
    SetTileColors(168, 179, waterEdge);
    SetTileColors(157, 158, water);
    SetTileColors(165, 166, water);
    SetTileColor(258, water);
    SetTileColor(264, water);
    SetTileColors(117, 118, death);
    SetTileColors(125, 126, death);
    SetTileColor(260, death);
    SetTileColor(266, death);
    SetTileColors(282, 285, ground);
    SetTileColor(257, ground);
    SetTileColor(259, ground);
    SetTileColors(261, 263, ground);
    SetTileColor(265, ground);
    SetTileColors(77, 84, rock);
    SetTileColors(286, 294, rock);
    SetTileColors(201, 209, arrow);
    SetTileColors(221, 224, yellowSwitch);
    SetTileColors(241, 242, ground);
    SetTileColors(237, 238, purple);
    SetTileColors(255, 256, purple);
    SetTileColors(225, 228, blue);
    SetTileColors(229, 232, green);
    SetTileColors(251, 252, green);
    SetTileColors(233, 236, red);
    SetTileColors(253, 254, red);
    SetTileColors(239, 240, orange);
    SetTileColors(247, 248, orange);
    SetTileColors(217, 218, blackPyramid);
    SetTileColors(249, 250, blackPyramid);
    SetTileColors(243, 246, timePyramid);
    SetTileColors(302, 323, brick);
    SetTileColors(213, 214, checkpointPyramid);
    SetTileColors(215, 216, checkpointSwitch);
    SetTileColors(92, 95, ground);
    return true;
}

RVA(0x000a5310, 0x855)
b32 CMiniMap::SetTileSet3Colors() {
    u16 ground = PackRgb16(0x4e, 0x78, 0x1c);
    u16 otherGround = PackRgb16(0x23, 0x23, 0x23);
    u16 wall = PackRgb16(0x24, 0x37, 0x0f);
    u16 water = PackRgb16(0x10, 0x28, 0x71);
    u16 waterEdge = PackRgb16(0x26, 0x62, 0x71);
    u16 death = PackRgb16(0xb4, 0x3d, 0x0b);
    u16 deathEdge = PackRgb16(0x64, 0x0c, 0x03);
    u16 bridge = PackRgb16(0xb0, 0x85, 0x1f);
    u16 rock = PackRgb16(0x59, 0x17, 0x0f);
    u16 arrow = PackRgb16(0xff, 0xd9, 0x13);
    u16 yellowSwitch = PackRgb16(0xff, 0xd2, 0x47);
    u16 purple = PackRgb16(0xa1, 0x2b, 0xff);
    u16 blue = PackRgb16(0x45, 0x7c, 0xff);
    u16 green = PackRgb16(0x45, 0xff, 0x45);
    u16 red = PackRgb16(0xff, 0x26, 0x26);
    u16 orange = PackRgb16(0xff, 0x92, 0x2b);
    u16 blackPyramid = PackRgb16(0xd7, 0xd7, 0xd7);
    u16 timePyramid = PackRgb16(0x37, 0x37, 0x37);
    u16 brick = PackRgb16(0xb4, 0x61, 0x39);
    u16 checkpointPyramid = PackRgb16(0x37, 0x30, 0x30);
    u16 checkpointSwitch = PackRgb16(0xa0, 0xa0, 0x27);
    SetTileColors(1, 8, ground);
    SetTileColors(17, 36, ground);
    SetTileColor(90, ground);
    SetTileColors(195, 196, ground);
    SetTileColor(199, ground);
    SetTileColor(301, ground);
    SetTileColors(9, 16, otherGround);
    SetTileColor(91, otherGround);
    SetTileColors(197, 198, otherGround);
    SetTileColors(40, 73, wall);
    SetTileColors(270, 281, wall);
    SetTileColors(104, 115, deathEdge);
    SetTileColors(120, 123, deathEdge);
    SetTileColors(128, 139, deathEdge);
    SetTileColors(144, 155, waterEdge);
    SetTileColors(160, 163, waterEdge);
    SetTileColors(168, 179, waterEdge);
    SetTileColors(157, 158, water);
    SetTileColors(165, 166, water);
    SetTileColor(258, water);
    SetTileColor(264, water);
    SetTileColors(117, 118, death);
    SetTileColors(125, 126, death);
    SetTileColor(260, death);
    SetTileColor(266, death);
    SetTileColors(282, 285, bridge);
    SetTileColor(257, bridge);
    SetTileColor(259, bridge);
    SetTileColors(261, 263, bridge);
    SetTileColor(265, bridge);
    SetTileColors(77, 84, rock);
    SetTileColors(286, 294, rock);
    SetTileColors(201, 209, arrow);
    SetTileColors(221, 224, yellowSwitch);
    SetTileColors(241, 242, ground);
    SetTileColors(237, 238, purple);
    SetTileColors(255, 256, purple);
    SetTileColors(225, 228, blue);
    SetTileColors(229, 232, green);
    SetTileColors(251, 252, green);
    SetTileColors(233, 236, red);
    SetTileColors(253, 254, red);
    SetTileColors(239, 240, orange);
    SetTileColors(247, 248, orange);
    SetTileColors(217, 218, blackPyramid);
    SetTileColors(249, 250, blackPyramid);
    SetTileColors(243, 246, timePyramid);
    SetTileColors(302, 323, brick);
    SetTileColors(213, 214, checkpointPyramid);
    SetTileColors(215, 216, checkpointSwitch);
    SetTileColors(92, 95, ground);
    return true;
}

RVA(0x000a5d90, 0x825)
b32 CMiniMap::SetTileSet4Colors() {
    u16 ground = PackRgb16(0x8b, 0x9f, 0xfd);
    u16 otherGround = PackRgb16(0x00, 0xc1, 0xa7);
    u16 wall = PackRgb16(0x47, 0x65, 0xf1);
    u16 water = PackRgb16(0x01, 0x00, 0x5e);
    u16 waterEdge = PackRgb16(0x0d, 0x20, 0xbe);
    u16 death = PackRgb16(0x00, 0x00, 0x00);
    u16 bridge = PackRgb16(0x45, 0x2e, 0x0d);
    u16 rock = PackRgb16(0xff, 0xc5, 0xe0);
    u16 arrow = PackRgb16(0xff, 0xd9, 0x13);
    u16 yellowSwitch = PackRgb16(0xff, 0xd2, 0x47);
    u16 purple = PackRgb16(0xa1, 0x2b, 0xff);
    u16 blue = PackRgb16(0x45, 0x7c, 0xff);
    u16 green = PackRgb16(0x45, 0xff, 0x45);
    u16 red = PackRgb16(0xff, 0x26, 0x26);
    u16 orange = PackRgb16(0xff, 0x92, 0x2b);
    u16 blackPyramid = PackRgb16(0xd7, 0xd7, 0xd7);
    u16 timePyramid = PackRgb16(0x37, 0x37, 0x37);
    u16 brick = PackRgb16(0xb4, 0x61, 0x39);
    u16 checkpointPyramid = PackRgb16(0x37, 0x30, 0x30);
    u16 checkpointSwitch = PackRgb16(0xa0, 0xa0, 0x27);
    SetTileColors(1, 8, ground);
    SetTileColors(17, 36, ground);
    SetTileColor(90, ground);
    SetTileColors(195, 196, ground);
    SetTileColor(199, ground);
    SetTileColor(301, ground);
    SetTileColors(9, 16, otherGround);
    SetTileColor(91, otherGround);
    SetTileColors(197, 198, otherGround);
    SetTileColors(40, 73, wall);
    SetTileColors(270, 281, wall);
    SetTileColors(104, 115, death);
    SetTileColors(120, 123, death);
    SetTileColors(128, 139, death);
    SetTileColors(144, 155, waterEdge);
    SetTileColors(160, 163, waterEdge);
    SetTileColors(168, 179, waterEdge);
    SetTileColors(157, 158, water);
    SetTileColors(165, 166, water);
    SetTileColor(258, water);
    SetTileColor(264, water);
    SetTileColors(117, 118, death);
    SetTileColors(125, 126, death);
    SetTileColor(260, death);
    SetTileColor(266, death);
    SetTileColors(282, 285, bridge);
    SetTileColor(257, bridge);
    SetTileColor(259, bridge);
    SetTileColors(261, 263, bridge);
    SetTileColor(265, bridge);
    SetTileColors(77, 84, rock);
    SetTileColors(286, 294, rock);
    SetTileColors(201, 209, arrow);
    SetTileColors(221, 224, yellowSwitch);
    SetTileColors(241, 242, ground);
    SetTileColors(237, 238, purple);
    SetTileColors(255, 256, purple);
    SetTileColors(225, 228, blue);
    SetTileColors(229, 232, green);
    SetTileColors(251, 252, green);
    SetTileColors(233, 236, red);
    SetTileColors(253, 254, red);
    SetTileColors(239, 240, orange);
    SetTileColors(247, 248, orange);
    SetTileColors(217, 218, blackPyramid);
    SetTileColors(249, 250, blackPyramid);
    SetTileColors(243, 246, timePyramid);
    SetTileColors(302, 323, brick);
    SetTileColors(213, 214, checkpointPyramid);
    SetTileColors(215, 216, checkpointSwitch);
    SetTileColors(92, 95, ground);
    return true;
}

// @early-stop
RVA(0x000a67d0, 0x864)
b32 CMiniMap::SetTileSet5Colors() {
    u16 ground = PackRgb16(0x3c, 0x0e, 0x15);
    u16 otherGround = PackRgb16(0x68, 0x08, 0x07);
    u16 wall = PackRgb16(0xf2, 0xfe, 0x9b);
    u16 water = PackRgb16(0x23, 0x7d, 0xb5);
    u16 waterEdge = PackRgb16(0x1b, 0x3c, 0x64);
    u16 death = PackRgb16(0x00, 0x00, 0x00);
    u16 bridge = PackRgb16(0x6e, 0x19, 0x46);
    u16 rock = PackRgb16(0xfc, 0xfc, 0xfc);
    u16 arrow = PackRgb16(0xff, 0xd9, 0x13);
    u16 yellowSwitch = PackRgb16(0xff, 0xd2, 0x47);
    u16 purple = PackRgb16(0xa1, 0x2b, 0xff);
    u16 blue = PackRgb16(0x45, 0x7c, 0xff);
    u16 green = PackRgb16(0x45, 0xff, 0x45);
    u16 red = PackRgb16(0xff, 0x26, 0x26);
    u16 orange = PackRgb16(0xff, 0x92, 0x2b);
    u16 blackPyramid = PackRgb16(0xd7, 0xd7, 0xd7);
    u16 timePyramid = PackRgb16(0x37, 0x37, 0x37);
    u16 brick = PackRgb16(0xb4, 0x61, 0x39);
    u16 checkpointPyramid = PackRgb16(0x37, 0x30, 0x30);
    u16 checkpointSwitch = PackRgb16(0xa0, 0xa0, 0x27);
    SetTileColors(1, 8, ground);
    SetTileColors(17, 36, ground);
    SetTileColor(90, ground);
    SetTileColors(195, 196, ground);
    SetTileColor(199, ground);
    SetTileColor(301, ground);
    SetTileColors(9, 16, otherGround);
    SetTileColor(91, otherGround);
    SetTileColors(197, 198, otherGround);
    SetTileColors(39, 74, wall);
    SetTileColors(270, 281, wall);
    SetTileColors(102, 113, death);
    SetTileColors(116, 121, death);
    SetTileColors(124, 138, death);
    SetTileColors(144, 155, waterEdge);
    SetTileColors(159, 163, waterEdge);
    SetTileColors(168, 179, waterEdge);
    SetTileColors(157, 158, water);
    SetTileColors(165, 166, water);
    SetTileColor(258, water);
    SetTileColor(264, water);
    SetTileColors(114, 115, death);
    SetTileColors(122, 123, death);
    SetTileColor(260, death);
    SetTileColor(266, death);
    SetTileColors(282, 285, bridge);
    SetTileColor(257, bridge);
    SetTileColor(259, bridge);
    SetTileColors(261, 263, bridge);
    SetTileColor(265, bridge);
    SetTileColors(77, 84, rock);
    SetTileColors(286, 294, rock);
    SetTileColors(201, 209, arrow);
    SetTileColors(221, 224, yellowSwitch);
    SetTileColors(241, 242, ground);
    SetTileColors(237, 238, purple);
    SetTileColors(255, 256, purple);
    SetTileColors(225, 228, blue);
    SetTileColors(229, 232, green);
    SetTileColors(251, 252, green);
    SetTileColors(233, 236, red);
    SetTileColors(253, 254, red);
    SetTileColors(239, 240, orange);
    SetTileColors(247, 248, orange);
    SetTileColors(217, 218, blackPyramid);
    SetTileColors(249, 250, blackPyramid);
    SetTileColors(243, 246, timePyramid);
    SetTileColors(302, 323, brick);
    SetTileColors(213, 214, checkpointPyramid);
    SetTileColors(215, 216, checkpointSwitch);
    SetTileColors(92, 95, ground);
    return true;
}

RVA(0x000a7260, 0x8c0)
b32 CMiniMap::SetTileSet6Colors() {
    u16 ground = PackRgb16(0x85, 0x73, 0x6f);
    u16 otherGround = PackRgb16(0x28, 0x25, 0xc8);
    u16 wall = PackRgb16(0xaf, 0xad, 0xc4);
    u16 water = PackRgb16(0x32, 0x99, 0xae);
    u16 waterEdge = PackRgb16(0x10, 0x77, 0x8c);
    u16 death = PackRgb16(0x35, 0x38, 0x42);
    u16 deathEdge = PackRgb16(0x4d, 0x50, 0x5a);
    u16 bridge = PackRgb16(0xa7, 0x83, 0x48);
    u16 rock = PackRgb16(0xfb, 0xfb, 0xfb);
    u16 arrow = PackRgb16(0xff, 0xd9, 0x13);
    u16 yellowSwitch = PackRgb16(0xff, 0xd2, 0x47);
    u16 purple = PackRgb16(0xa1, 0x2b, 0xff);
    u16 blue = PackRgb16(0x45, 0x7c, 0xff);
    u16 green = PackRgb16(0x45, 0xff, 0x45);
    u16 red = PackRgb16(0xff, 0x26, 0x26);
    u16 orange = PackRgb16(0xff, 0x92, 0x2b);
    u16 blackPyramid = PackRgb16(0xd7, 0xd7, 0xd7);
    u16 timePyramid = PackRgb16(0x37, 0x37, 0x37);
    u16 brick = PackRgb16(0xb4, 0x61, 0x39);
    u16 checkpointPyramid = PackRgb16(0x37, 0x30, 0x30);
    u16 checkpointSwitch = PackRgb16(0xa0, 0xa0, 0x27);
    SetTileColors(1, 8, ground);
    SetTileColors(17, 36, ground);
    SetTileColor(90, ground);
    SetTileColors(195, 196, ground);
    SetTileColor(199, ground);
    SetTileColor(301, ground);
    SetTileColors(9, 16, otherGround);
    SetTileColor(91, otherGround);
    SetTileColors(197, 198, otherGround);
    SetTileColors(39, 74, wall);
    SetTileColors(270, 281, wall);
    SetTileColors(102, 113, deathEdge);
    SetTileColors(116, 121, deathEdge);
    SetTileColors(124, 138, deathEdge);
    SetTileColors(144, 155, waterEdge);
    SetTileColors(159, 163, waterEdge);
    SetTileColors(168, 179, waterEdge);
    SetTileColors(157, 158, water);
    SetTileColors(165, 166, water);
    SetTileColor(258, water);
    SetTileColor(264, water);
    SetTileColors(114, 115, death);
    SetTileColors(122, 123, death);
    SetTileColor(260, death);
    SetTileColor(266, death);
    SetTileColors(282, 285, bridge);
    SetTileColor(257, bridge);
    SetTileColor(259, bridge);
    SetTileColors(261, 263, bridge);
    SetTileColor(265, bridge);
    SetTileColors(77, 84, rock);
    SetTileColors(286, 294, rock);
    SetTileColors(201, 209, arrow);
    SetTileColors(221, 224, yellowSwitch);
    SetTileColors(241, 242, ground);
    SetTileColors(237, 238, purple);
    SetTileColors(255, 256, purple);
    SetTileColors(225, 228, blue);
    SetTileColors(229, 232, green);
    SetTileColors(251, 252, green);
    SetTileColors(233, 236, red);
    SetTileColors(253, 254, red);
    SetTileColors(239, 240, orange);
    SetTileColors(247, 248, orange);
    SetTileColors(217, 218, blackPyramid);
    SetTileColors(249, 250, blackPyramid);
    SetTileColors(243, 246, timePyramid);
    SetTileColors(302, 323, brick);
    SetTileColors(213, 214, checkpointPyramid);
    SetTileColors(215, 216, checkpointSwitch);
    SetTileColor(259, otherGround);
    SetTileColor(265, ground);
    SetTileColors(92, 95, ground);
    return true;
}

RVA(0x000a7d50, 0x94f)
b32 CMiniMap::SetTileSet7Colors() {
    u16 ground = PackRgb16(0x40, 0xb5, 0x13);
    u16 otherGround = PackRgb16(0x00, 0x7a, 0x2f);
    u16 wall = PackRgb16(0x68, 0x71, 0x7c);
    u16 water = PackRgb16(0x6a, 0xb9, 0xff);
    u16 waterEdge = PackRgb16(0x43, 0x85, 0xff);
    u16 death = PackRgb16(0xc3, 0xc0, 0x73);
    u16 deathEdge = PackRgb16(0x86, 0x8b, 0x7f);
    u16 bridge = PackRgb16(0x78, 0x78, 0x5f);
    u16 rock = PackRgb16(0x81, 0x55, 0xf6);
    u16 arrow = PackRgb16(0xff, 0xd9, 0x13);
    u16 yellowSwitch = PackRgb16(0xff, 0xd2, 0x47);
    u16 purple = PackRgb16(0xa1, 0x2b, 0xff);
    u16 blue = PackRgb16(0x45, 0x7c, 0xff);
    u16 green = PackRgb16(0x45, 0xff, 0x45);
    u16 red = PackRgb16(0xff, 0x26, 0x26);
    u16 orange = PackRgb16(0xff, 0x92, 0x2b);
    u16 blackPyramid = PackRgb16(0xd7, 0xd7, 0xd7);
    u16 timePyramid = PackRgb16(0x37, 0x37, 0x37);
    u16 brick = PackRgb16(0xb4, 0x61, 0x39);
    u16 checkpointPyramid = PackRgb16(0x37, 0x30, 0x30);
    u16 checkpointSwitch = PackRgb16(0xa0, 0xa0, 0x27);
    u16 steadyBridge = PackRgb16(0xe2, 0x70, 0x00);
    u16 crumblingBridge = PackRgb16(0xa1, 0xf5, 0xff);
    u16 toggleBridge = PackRgb16(0xfd, 0xe5, 0x00);
    SetTileColors(1, 8, ground);
    SetTileColors(17, 36, ground);
    SetTileColor(90, ground);
    SetTileColors(195, 196, ground);
    SetTileColor(199, ground);
    SetTileColor(301, ground);
    SetTileColors(9, 16, otherGround);
    SetTileColor(91, otherGround);
    SetTileColors(197, 198, otherGround);
    SetTileColors(39, 74, wall);
    SetTileColors(270, 281, wall);
    SetTileColors(102, 113, deathEdge);
    SetTileColors(116, 121, deathEdge);
    SetTileColors(124, 138, deathEdge);
    SetTileColors(144, 155, waterEdge);
    SetTileColors(159, 163, waterEdge);
    SetTileColors(168, 179, waterEdge);
    SetTileColors(157, 158, water);
    SetTileColors(165, 166, water);
    SetTileColor(258, water);
    SetTileColor(264, water);
    SetTileColors(114, 115, death);
    SetTileColors(122, 123, death);
    SetTileColor(260, death);
    SetTileColor(266, death);
    SetTileColors(282, 285, bridge);
    SetTileColor(257, bridge);
    SetTileColor(259, bridge);
    SetTileColors(261, 263, bridge);
    SetTileColor(265, bridge);
    SetTileColors(77, 84, rock);
    SetTileColors(286, 294, rock);
    SetTileColors(201, 209, arrow);
    SetTileColors(221, 224, yellowSwitch);
    SetTileColors(241, 242, ground);
    SetTileColors(237, 238, purple);
    SetTileColors(255, 256, purple);
    SetTileColors(225, 228, blue);
    SetTileColors(229, 232, green);
    SetTileColors(251, 252, green);
    SetTileColors(233, 236, red);
    SetTileColors(253, 254, red);
    SetTileColors(239, 240, orange);
    SetTileColors(247, 248, orange);
    SetTileColors(217, 218, blackPyramid);
    SetTileColors(249, 250, blackPyramid);
    SetTileColors(243, 246, timePyramid);
    SetTileColors(302, 323, brick);
    SetTileColors(213, 214, checkpointPyramid);
    SetTileColors(215, 216, checkpointSwitch);
    SetTileColor(257, steadyBridge);
    SetTileColor(259, steadyBridge);
    SetTileColors(261, 262, crumblingBridge);
    SetTileColor(263, toggleBridge);
    SetTileColor(265, toggleBridge);
    SetTileColors(92, 95, ground);
    return true;
}

RVA(0x000a8900, 0x926)
b32 CMiniMap::SetTileSet8Colors() {
    u16 ground = PackRgb16(0x5e, 0x5e, 0x5e);
    u16 otherGround = PackRgb16(0x28, 0x28, 0x28);
    u16 wall = PackRgb16(0x96, 0x96, 0x96);
    u16 water = PackRgb16(0x30, 0x64, 0x6f);
    u16 waterEdge = PackRgb16(0x33, 0x50, 0x57);
    u16 death = PackRgb16(0x00, 0x00, 0x00);
    u16 bridge = PackRgb16(0x78, 0x78, 0x5f);
    u16 rock = PackRgb16(0x94, 0xa7, 0xbd);
    u16 arrow = PackRgb16(0xff, 0xd9, 0x13);
    u16 yellowSwitch = PackRgb16(0xff, 0xd2, 0x47);
    u16 purple = PackRgb16(0xa1, 0x2b, 0xff);
    u16 blue = PackRgb16(0x45, 0x7c, 0xff);
    u16 green = PackRgb16(0x45, 0xff, 0x45);
    u16 red = PackRgb16(0xff, 0x26, 0x26);
    u16 orange = PackRgb16(0xff, 0x92, 0x2b);
    u16 blackPyramid = PackRgb16(0xd7, 0xd7, 0xd7);
    u16 timePyramid = PackRgb16(0x37, 0x37, 0x37);
    u16 brick = PackRgb16(0xb4, 0x61, 0x39);
    u16 checkpointPyramid = PackRgb16(0x37, 0x30, 0x30);
    u16 checkpointSwitch = PackRgb16(0xa0, 0xa0, 0x27);
    u16 steadyBridge = PackRgb16(0x12, 0xd2, 0x18);
    u16 crumblingBridge = PackRgb16(0x00, 0x72, 0xe4);
    u16 toggleBridge = PackRgb16(0xe4, 0x00, 0x26);
    SetTileColors(1, 8, ground);
    SetTileColors(17, 36, ground);
    SetTileColor(90, ground);
    SetTileColors(195, 196, ground);
    SetTileColor(199, ground);
    SetTileColor(301, ground);
    SetTileColors(9, 16, otherGround);
    SetTileColor(91, otherGround);
    SetTileColors(197, 198, otherGround);
    SetTileColors(39, 74, wall);
    SetTileColors(270, 281, wall);
    SetTileColors(102, 113, death);
    SetTileColors(116, 121, death);
    SetTileColors(124, 138, death);
    SetTileColors(144, 155, waterEdge);
    SetTileColors(159, 163, waterEdge);
    SetTileColors(168, 179, waterEdge);
    SetTileColors(157, 158, water);
    SetTileColors(165, 166, water);
    SetTileColor(258, water);
    SetTileColor(264, water);
    SetTileColors(114, 115, death);
    SetTileColors(122, 123, death);
    SetTileColor(260, death);
    SetTileColor(266, death);
    SetTileColors(282, 285, bridge);
    SetTileColor(257, bridge);
    SetTileColor(259, bridge);
    SetTileColors(261, 263, bridge);
    SetTileColor(265, bridge);
    SetTileColors(77, 84, rock);
    SetTileColors(286, 294, rock);
    SetTileColors(201, 209, arrow);
    SetTileColors(221, 224, yellowSwitch);
    SetTileColors(241, 242, ground);
    SetTileColors(237, 238, purple);
    SetTileColors(255, 256, purple);
    SetTileColors(225, 228, blue);
    SetTileColors(229, 232, green);
    SetTileColors(251, 252, green);
    SetTileColors(233, 236, red);
    SetTileColors(253, 254, red);
    SetTileColors(239, 240, orange);
    SetTileColors(247, 248, orange);
    SetTileColors(217, 218, blackPyramid);
    SetTileColors(249, 250, blackPyramid);
    SetTileColors(243, 246, timePyramid);
    SetTileColors(302, 323, brick);
    SetTileColors(213, 214, checkpointPyramid);
    SetTileColors(215, 216, checkpointSwitch);
    SetTileColor(257, steadyBridge);
    SetTileColor(259, steadyBridge);
    SetTileColors(261, 262, crumblingBridge);
    SetTileColor(263, toggleBridge);
    SetTileColor(265, toggleBridge);
    SetTileColors(92, 95, ground);
    return true;
}

RVA(0x000a9480, 0x5c)
b32 CMiniMap::OnLButtonDown(u16, i32 cursorX, i32 cursorY) {
    Coord cell;
    if (!ScreenPointToCell(cursorX, cursorY, &cell, MINIMAP_SNAP_MARGIN_PX)) {
        return false;
    }

    CPlay* play = static_cast<CPlay*>(m_gameMgr->GetCurrentState());
    if (play != NULL) {
        play->SetCameraPosition(
            cell.m_x * TILE_SIZE_PX + TILE_HALF_PX,
            cell.m_y * TILE_SIZE_PX + TILE_HALF_PX
        );
    }
    m_panActive = true;
    return true;
}

RVA(0x000a9500, 0x16)
b32 CMiniMap::OnLButtonUp(u16, i32, i32) {
    if (m_panActive) {
        m_panActive = false;
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000a9530, 0x5)
b32 CMiniMap::OnRButtonDown(u16, i32, i32) {
    return false;
}

RVA(0x000a9550, 0x5b)
b32 CMiniMap::OnRButtonUp(u16, i32 cursorX, i32 cursorY) {
    Coord cell;
    if (!ScreenPointToCell(cursorX, cursorY, &cell, MINIMAP_SNAP_MARGIN_PX)) {
        return false;
    }
    g_gameReg->GetTriggerMgr()->HandleTargetSelection(
        cell.m_x * TILE_SIZE_PX + TILE_HALF_PX,
        cell.m_y * TILE_SIZE_PX + TILE_HALF_PX,
        0,
        0,
        0,
        TARGET_SELECTION_AUTO,
        1
    );
    return true;
}

RVA(0x000a95d0, 0x69)
b32 CMiniMap::OnMouseMove(u16, i32 cursorX, i32 cursorY) {
    if (!m_panActive) {
        return false;
    }
    Coord cell;
    if (!ScreenPointToCell(cursorX, cursorY, &cell, MINIMAP_SNAP_MARGIN_PX)) {
        return false;
    }
    CPlay* play = static_cast<CPlay*>(m_gameMgr->GetCurrentState());
    if (play != NULL) {
        play->SetCameraPosition(
            cell.m_x * TILE_SIZE_PX + TILE_HALF_PX,
            cell.m_y * TILE_SIZE_PX + TILE_HALF_PX
        );
    }
    return true;
}

RVA(0x000a9660, 0xca)
b32 CMiniMap::ScreenPointToCell(i32 cursorX, i32 cursorY, Coord* cell, i32 snapMargin) {
    if (cursorX < m_boundsRect.left || cursorX > m_boundsRect.right || cursorY < m_boundsRect.top
        || cursorY > m_boundsRect.bottom) {
        return false;
    }
    if (snapMargin > 0) {
        if (cursorX < m_drawRect.left && m_drawRect.left - cursorX <= snapMargin) {
            cursorX = m_drawRect.left;
        }
        if (cursorX > m_drawRect.right && cursorX - m_drawRect.right <= snapMargin) {
            cursorX = m_drawRect.right;
        }
        if (cursorY < m_drawRect.top && m_drawRect.top - cursorY <= snapMargin) {
            cursorY = m_drawRect.top;
        }
        if (cursorY > m_drawRect.bottom && cursorY - m_drawRect.bottom <= snapMargin) {
            cursorY = m_drawRect.bottom;
        }
    }
    if (cursorX < m_drawRect.left || cursorX > m_drawRect.right || cursorY < m_drawRect.top
        || cursorY > m_drawRect.bottom) {
        return false;
    }

    cell->m_x = cursorX - m_drawRect.left;
    cell->m_y = cursorY - m_drawRect.top;
    cell->m_x /= m_cellScale;
    cell->m_y /= m_cellScale;
    return true;
}
