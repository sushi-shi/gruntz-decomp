#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDPalette.h>
#include <Enums.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/GruntPaletteTable.h>
#include <RezMgr/rezmgr.h>
#include <ShadeTable/ShadeTableCache.h>
#include <Utils/MapTyped.h>
#include <Wap/Wap.h>
#include <Wwd/DDrawPaletteRegistry.h>
#include <Wwd/DDrawPaletteResource.h>

#include <stdio.h>

RVA(0x000e2250, 0x26)
b32 CGruntPaletteTable::Init(CShadeTableCache* cache, CWap* world) {
    if (!cache) {
        return false;
    }
    m_shadeCache = cache;
    m_world = world;
    m_built = false;
    return true;
}

RVA(0x000e2290, 0x2a)
void CGruntPaletteTable::Reset() {
    Clear();
    m_shadeCache = NULL;
    m_world = NULL;
    m_built = false;
    for (i32 i = 0; i < TINT_COUNT; i++) {
        m_toolPalettes[i] = NULL;
        m_toyPalettes[i] = NULL;
    }
}

RVA(0x000e22d0, 0x6e)
void CGruntPaletteTable::Clear() {
    if (m_shadeCache) {
        for (i32 i = 0; i < TINT_COUNT; i++) {
            CGruntPalette* a = GetTool(i);
            if (a) {
                a->Free();
                delete a;
            }
            CGruntPalette* b = GetToy(i);
            if (b) {
                b->Free();
                delete b;
            }
        }
        for (i32 j = 0; j < TINT_COUNT; j++) {
            m_toolPalettes[j] = NULL;
            m_toyPalettes[j] = NULL;
        }
        m_built = false;
    }
}

RVA(0x000e2360, 0x15)
CGruntPalette* CGruntPaletteTable::GetTool(i32 colorId) {
    if (static_cast<u32>(colorId) >= TINT_COUNT) {
        return NULL;
    }
    return m_toolPalettes[colorId];
}

RVA(0x000e2390, 0x15)
CGruntPalette* CGruntPaletteTable::GetToy(i32 colorId) {
    if (static_cast<u32>(colorId) >= TINT_COUNT) {
        return NULL;
    }
    return m_toyPalettes[colorId];
}

RVA(0x000e23c0, 0x2d)
CShadeTable* CGruntPaletteTable::GetShadeTable(i32 colorIndex, i32 usingToy) {
    if (static_cast<u32>(colorIndex) >= TINT_COUNT) {
        return NULL;
    }
    CGruntPalette* palette = usingToy ? m_toyPalettes[colorIndex] : m_toolPalettes[colorIndex];
    if (!palette) {
        return NULL;
    }
    return palette->m_shadeTable;
}

RVA(0x000e2400, 0x39e)
b32 CGruntPaletteTable::BuildToolToyColorTable(CRezMgr* src) {
    if (!src) {
        return false;
    }
    if (m_built != false) {
        return true;
    }
    if (!LoadToolToyPalettes(src)) {
        return false;
    }
    CGruntPalette* r;
    r = Add("BLACKTOOL", TINT_BLACK);
    if (!r) {
        return false;
    }
    AT(m_toolPalettes, TINT_BLACK) = r;
    r = Add("BLACKTOY", TINT_BLACK);
    if (!r) {
        return false;
    }
    AT(m_toyPalettes, TINT_BLACK) = r;
    r = Add("DKBLUETOOL", TINT_DKBLUE);
    if (!r) {
        return false;
    }
    AT(m_toolPalettes, TINT_DKBLUE) = r;
    r = Add("DKBLUETOY", TINT_DKBLUE);
    if (!r) {
        return false;
    }
    AT(m_toyPalettes, TINT_DKBLUE) = r;
    r = Add("DKGREENTOOL", TINT_DKGREEN);
    if (!r) {
        return false;
    }
    AT(m_toolPalettes, TINT_DKGREEN) = r;
    r = Add("DKGREENTOY", TINT_DKGREEN);
    if (!r) {
        return false;
    }
    AT(m_toyPalettes, TINT_DKGREEN) = r;
    r = Add("TURQTOOL", TINT_TURQ);
    if (!r) {
        return false;
    }
    AT(m_toolPalettes, TINT_TURQ) = r;
    r = Add("TURQTOY", TINT_TURQ);
    if (!r) {
        return false;
    }
    AT(m_toyPalettes, TINT_TURQ) = r;
    r = Add("DKREDTOOL", TINT_DKRED);
    if (!r) {
        return false;
    }
    AT(m_toolPalettes, TINT_DKRED) = r;
    r = Add("DKREDTOY", TINT_DKRED);
    if (!r) {
        return false;
    }
    AT(m_toyPalettes, TINT_DKRED) = r;
    r = Add("PURPLETOOL", TINT_PURPLE);
    if (!r) {
        return false;
    }
    AT(m_toolPalettes, TINT_PURPLE) = r;
    r = Add("PURPLETOY", TINT_PURPLE);
    if (!r) {
        return false;
    }
    AT(m_toyPalettes, TINT_PURPLE) = r;
    r = Add("DKYELLOWTOOL", TINT_DKYELLOW);
    if (!r) {
        return false;
    }
    AT(m_toolPalettes, TINT_DKYELLOW) = r;
    r = Add("DKYELLOWTOY", TINT_DKYELLOW);
    if (!r) {
        return false;
    }
    AT(m_toyPalettes, TINT_DKYELLOW) = r;
    r = Add("GREYTOOL", TINT_GREY);
    if (!r) {
        return false;
    }
    AT(m_toolPalettes, TINT_GREY) = r;
    r = Add("GREYTOY", TINT_GREY);
    if (!r) {
        return false;
    }
    AT(m_toyPalettes, TINT_GREY) = r;
    r = Add("BLUETOOL", TINT_BLUE);
    if (!r) {
        return false;
    }
    AT(m_toolPalettes, TINT_BLUE) = r;
    r = Add("BLUETOY", TINT_BLUE);
    if (!r) {
        return false;
    }
    AT(m_toyPalettes, TINT_BLUE) = r;
    r = Add("GREENTOOL", TINT_GREEN);
    if (!r) {
        return false;
    }
    AT(m_toolPalettes, TINT_GREEN) = r;
    r = Add("GREENTOY", TINT_GREEN);
    if (!r) {
        return false;
    }
    AT(m_toyPalettes, TINT_GREEN) = r;
    r = Add("CYANTOOL", TINT_CYAN);
    if (!r) {
        return false;
    }
    AT(m_toolPalettes, TINT_CYAN) = r;
    r = Add("CYANTOY", TINT_CYAN);
    if (!r) {
        return false;
    }
    AT(m_toyPalettes, TINT_CYAN) = r;
    r = Add("REDTOOL", TINT_RED);
    if (!r) {
        return false;
    }
    AT(m_toolPalettes, TINT_RED) = r;
    r = Add("REDTOY", TINT_RED);
    if (!r) {
        return false;
    }
    AT(m_toyPalettes, TINT_RED) = r;
    r = Add("PINKTOOL", TINT_PINK);
    if (!r) {
        return false;
    }
    AT(m_toolPalettes, TINT_PINK) = r;
    r = Add("PINKTOY", TINT_PINK);
    if (!r) {
        return false;
    }
    AT(m_toyPalettes, TINT_PINK) = r;
    r = Add("YELLOWTOOL", TINT_YELLOW);
    if (!r) {
        return false;
    }
    AT(m_toolPalettes, TINT_YELLOW) = r;
    r = Add("YELLOWTOY", TINT_YELLOW);
    if (!r) {
        return false;
    }
    AT(m_toyPalettes, TINT_YELLOW) = r;
    r = Add("WHITETOOL", TINT_WHITE);
    if (!r) {
        return false;
    }
    AT(m_toolPalettes, TINT_WHITE) = r;
    r = Add("WHITETOY", TINT_WHITE);
    if (!r) {
        return false;
    }
    AT(m_toyPalettes, TINT_WHITE) = r;
    r = Add("ORANGETOOL", TINT_ORANGE);
    if (!r) {
        return false;
    }
    AT(m_toolPalettes, TINT_ORANGE) = r;
    r = Add("ORANGETOY", TINT_ORANGE);
    if (!r) {
        return false;
    }
    AT(m_toyPalettes, TINT_ORANGE) = r;
    r = Add("HOTPINKTOOL", TINT_HOTPINK);
    if (!r) {
        return false;
    }
    AT(m_toolPalettes, TINT_HOTPINK) = r;
    r = Add("HOTPINKTOY", TINT_HOTPINK);
    if (!r) {
        return false;
    }
    AT(m_toyPalettes, TINT_HOTPINK) = r;
    m_built = true;
    return true;
}

RVA(0x000e2890, 0xb6)
CGruntPalette* CGruntPaletteTable::Add(char* szName, ColorTint kind) {
    CDDrawPaletteResource* rec =
        MapFind<CDDrawPaletteResource>(m_world->GetPaletteRegistry()->m_palettesByName, szName);
    if (!rec) {
        return NULL;
    }

    PALETTEENTRY* entries = rec->m_palette->m_entries;
    if (!entries) {
        return NULL;
    }
    CShadeTable* alpha = m_shadeCache->Palette16Table(entries);
    if (!alpha) {
        return NULL;
    }
    CGruntPalette* node = new CGruntPalette;
    if (node->Build(m_shadeCache, alpha, kind) == false) {
        if (node) {
            node->Free();
            delete node;
        }
        return NULL;
    }
    return node;
}

RVA(0x000e2980, 0x2cd)
b32 CGruntPaletteTable::LoadToolToyPalettes(CRezMgr* src) {

    if (src && LoadGruntzPalette(src, "BLACKTOOL") && LoadGruntzPalette(src, "BLACKTOY")
        && LoadGruntzPalette(src, "DKBLUETOOL") && LoadGruntzPalette(src, "DKBLUETOY")
        && LoadGruntzPalette(src, "DKGREENTOOL") && LoadGruntzPalette(src, "DKGREENTOY")
        && LoadGruntzPalette(src, "TURQTOOL") && LoadGruntzPalette(src, "TURQTOY")
        && LoadGruntzPalette(src, "DKREDTOOL") && LoadGruntzPalette(src, "DKREDTOY")
        && LoadGruntzPalette(src, "PURPLETOOL") && LoadGruntzPalette(src, "PURPLETOY")
        && LoadGruntzPalette(src, "DKYELLOWTOOL") && LoadGruntzPalette(src, "DKYELLOWTOY")
        && LoadGruntzPalette(src, "GREYTOOL") && LoadGruntzPalette(src, "GREYTOY")
        && LoadGruntzPalette(src, "BLUETOOL") && LoadGruntzPalette(src, "BLUETOY")
        && LoadGruntzPalette(src, "GREENTOOL") && LoadGruntzPalette(src, "GREENTOY")
        && LoadGruntzPalette(src, "CYANTOOL") && LoadGruntzPalette(src, "CYANTOY")
        && LoadGruntzPalette(src, "REDTOOL") && LoadGruntzPalette(src, "REDTOY")
        && LoadGruntzPalette(src, "PINKTOOL") && LoadGruntzPalette(src, "PINKTOY")
        && LoadGruntzPalette(src, "YELLOWTOOL") && LoadGruntzPalette(src, "YELLOWTOY")
        && LoadGruntzPalette(src, "WHITETOOL") && LoadGruntzPalette(src, "WHITETOY")
        && LoadGruntzPalette(src, "ORANGETOOL") && LoadGruntzPalette(src, "ORANGETOY")
        && LoadGruntzPalette(src, "HOTPINKTOOL") && LoadGruntzPalette(src, "HOTPINKTOY")) {
        return true;
    }
    return false;
}

RVA(0x000e2d10, 0xa1)
b32 CGruntPaletteTable::LoadGruntzPalette(CRezMgr* src, const char* name) {
    if (!src) {
        return false;
    }

    if (MapFind<CDDrawPaletteResource>(m_world->GetPaletteRegistry()->m_palettesByName, name)) {
        return true;
    }

    char buf[0x40];
    sprintf(buf, "GRUNTZ_PALETTEZ_%s", name);
    CRezItm* pal = (src)->GetRezFromPath(buf, REZ_TAG_PAL);
    if (!pal) {
        return false;
    }
    return m_world->GetPaletteRegistry()->LoadPalette(pal, NULL, 0) != NULL;
}
