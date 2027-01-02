#ifndef GRUNTZ_GRUNTZ_GRUNTPALETTETABLE_H
#define GRUNTZ_GRUNTZ_GRUNTPALETTETABLE_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/SpriteTeamColorVariant.h>
#include <Ints.h>
#include <ShadeTable/ShadeTableCache.h>

class CGruntPalette {
public:
    CGruntPalette();

    i32 Build(CShadeTableCache* cache, CShadeTable* shade, ColorTint kind);
    void Free();

    void GetTeamColor(SpriteTeamColorVariant variant, u16& color) const {
        switch (variant) {
            case SPRITE_TEAM_COLOR_PRIMARY:
                color = m_primaryTeamColor;
                break;
            case SPRITE_TEAM_COLOR_SECONDARY:
                color = m_secondaryTeamColor;
                break;
            case SPRITE_TEAM_COLOR_TERTIARY:
                color = m_tertiaryTeamColor;
                break;
            default:
                color = m_primaryTeamColor;
                break;
        }
    }
    CShadeTableCache* m_cache;
    CShadeTable* m_shadeTable;
    u16 m_primaryTeamColor;
    u16 m_tertiaryTeamColor;
    u16 m_secondaryTeamColor;
};

inline CGruntPalette::CGruntPalette() {
    m_cache = NULL;
    m_shadeTable = NULL;
}

class CShadeTableCache;

class CWap;

class CRezMgr;
class CGruntPaletteTable {
public:
    CGruntPaletteTable();
    ~CGruntPaletteTable();

    i32 Init(CShadeTableCache* cache, CWap* world);

    void Reset();

    void Clear();

    CGruntPalette* GetTool(i32 colorId);

    void GetToolColor(i32 colorId, SpriteTeamColorVariant variant, u16& color) {
        CGruntPalette* sprite = GetTool(colorId);
        if (sprite == NULL) {
            color = 0;
            return;
        }
        sprite->GetTeamColor(variant, color);
    }

    CGruntPalette* GetToy(i32 colorId);

    CShadeTable* GetShadeTable(i32 colorIndex, i32 usingToy);

    CGruntPalette* Add(char* szName, ColorTint kind);

    i32 LoadGruntzPalette(CRezMgr* src, const char* name);

    i32 LoadToolToyPalettes(CRezMgr* src);

    i32 BuildToolToyColorTable(CRezMgr* src);

    CShadeTableCache* m_shadeCache;
    CWap* m_world;
    CGruntPalette* m_toolPalettes[TINT_COUNT];
    CGruntPalette* m_toyPalettes[TINT_COUNT];
    b32 m_built;
};

inline CGruntPaletteTable::CGruntPaletteTable() {
    m_shadeCache = NULL;
    m_world = NULL;
    m_built = false;
    for (i32 i = 0; i < TINT_COUNT; ++i) {
        m_toolPalettes[i] = NULL;
        m_toyPalettes[i] = NULL;
    }
}

inline CGruntPaletteTable::~CGruntPaletteTable() {
    Reset();
}

#endif // GRUNTZ_GRUNTZ_GRUNTPALETTETABLE_H
