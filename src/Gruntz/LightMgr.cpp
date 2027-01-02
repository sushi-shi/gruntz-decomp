#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/LightMgr.h>

#include <Gruntz/GameRegistry.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <ShadeBlit/DDrawShadeBlit.h>
#include <ShadeTable/ShadeTableCache.h>
#include <Wap/CImage.h>
#include <Wap/ImageSet.h>

#include <string.h>

struct CShadeTable;

RVA(0x0009dad0, 0x14a)
i32 CLightMgr::Init(CGruntzMgr* gameMgr, unsigned long flags) {
    if (!gameMgr) {
        return 0;
    }
    m_gameMgr = gameMgr;
    m_flags = flags;
    m_world = gameMgr->World();
    m_cache = gameMgr->GetShadeCache();

    if (!m_cache) {
        return 0;
    }
    m_greyTable = m_cache->Rgb444Table();
    if (!m_greyTable) {
        return 0;
    }
    m_tables[0] = m_cache->BrightenTable(2.0f);
    if (!m_tables[0]) {
        return 0;
    }
    m_tables[1] = m_cache->TintTable(RGB(255, 0, 0));
    if (!m_tables[1]) {
        return 0;
    }
    m_tables[2] = m_cache->TintTable(RGB(0, 255, 0));
    // Retail bug: this tests the table before it once more. It should be m_tables[2].
    if (!m_tables[1]) {
        return 0;
    }
    m_tables[3] = m_cache->TintTable(RGB(0, 0, 255));
    if (!m_tables[3]) {
        return 0;
    }
    m_tables[4] = m_cache->TintTable(RGB(255, 255, 0));
    if (!m_tables[4]) {
        return 0;
    }
    m_tables[5] = m_cache->TintTable(RGB(32, 32, 32));
    if (!m_tables[5]) {
        return 0;
    }
    m_tables[6] = m_cache->TintTable(RGB(128, 128, 255));
    if (!m_tables[6]) {
        return 0;
    }
    m_tables[7] = m_cache->TintTable(RGB(192, 0, 192));
    if (!m_tables[7]) {
        return 0;
    }
    m_tables[8] = m_cache->TintTable(RGB(192, 96, 0));
    if (!m_tables[8]) {
        return 0;
    }
    m_tables[9] = m_cache->TintTable(RGB(192, 192, 192));
    if (!m_tables[9]) {
        return 0;
    }
    CDDrawShadeBlit::SetDefaultShadeTable(m_greyTable, SHADE_RGB444_TABLE);
    return 1;
}

RVA(0x0009dc80, 0x1d)
void CLightMgr::Term() {
    m_gameMgr = NULL;
    m_world = NULL;
    m_cache = NULL;
    m_greyTable = NULL;
    memset(m_tables, 0, sizeof(m_tables));
}

RVA(0x0009dcb0, 0x41)
i32 CLightMgr::ApplyShadeTable(CImageSet* imageSet, i32 tableIndex, ShadeMode mode) {
    if (!imageSet) {
        return 0;
    }
    if (tableIndex < 0 || tableIndex >= 10) {
        tableIndex = 0;
    }
    CShadeTable* table = m_tables[tableIndex];
    imageSet->SetAllShadeModes(mode);

    imageSet->SetAllShadeTables(table);
    return 1;
}
