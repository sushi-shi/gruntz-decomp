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
b32 CLightMgr::Init(CGruntzMgr* gameMgr, unsigned long flags) {
    if (!gameMgr) {
        return false;
    }
    m_gameMgr = gameMgr;
    m_flags = flags;
    m_world = gameMgr->World();
    m_cache = gameMgr->GetShadeCache();

    if (!m_cache) {
        return false;
    }
    m_greyTable = m_cache->Rgb444Table();
    if (!m_greyTable) {
        return false;
    }
    m_tables[LMCT_LIGHT] = m_cache->BrightenTable(2.0f);
    if (!m_tables[LMCT_LIGHT]) {
        return false;
    }
    m_tables[LMCT_RED] = m_cache->TintTable(RGB(255, 0, 0));
    if (!m_tables[LMCT_RED]) {
        return false;
    }
    m_tables[LMCT_GREEN] = m_cache->TintTable(RGB(0, 255, 0));
    // Retail bug: this tests the table before it once more. It should be the green one.
    if (!m_tables[LMCT_RED]) {
        return false;
    }
    m_tables[LMCT_BLUE] = m_cache->TintTable(RGB(0, 0, 255));
    if (!m_tables[LMCT_BLUE]) {
        return false;
    }
    m_tables[LMCT_YELLOW] = m_cache->TintTable(RGB(255, 255, 0));
    if (!m_tables[LMCT_YELLOW]) {
        return false;
    }
    m_tables[LMCT_BLACK] = m_cache->TintTable(RGB(32, 32, 32));
    if (!m_tables[LMCT_BLACK]) {
        return false;
    }
    m_tables[LMCT_LTBLUE] = m_cache->TintTable(RGB(128, 128, 255));
    if (!m_tables[LMCT_LTBLUE]) {
        return false;
    }
    m_tables[LMCT_PURPLE] = m_cache->TintTable(RGB(192, 0, 192));
    if (!m_tables[LMCT_PURPLE]) {
        return false;
    }
    m_tables[LMCT_ORANGE] = m_cache->TintTable(RGB(192, 96, 0));
    if (!m_tables[LMCT_ORANGE]) {
        return false;
    }
    m_tables[LMCT_GREY] = m_cache->TintTable(RGB(192, 192, 192));
    if (!m_tables[LMCT_GREY]) {
        return false;
    }
    CDDrawShadeBlit::SetDefaultShadeTable(m_greyTable, SHADE_RGB444_TABLE);
    return true;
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
b32 CLightMgr::ApplyShadeTable(CImageSet* imageSet, i32 tableIndex, ShadeMode mode) {
    if (!imageSet) {
        return false;
    }
    if (tableIndex < 0 || tableIndex >= LMCT_COUNT) {
        tableIndex = LMCT_LIGHT;
    }
    CShadeTable* table = m_tables[tableIndex];
    imageSet->SetAllShadeModes(mode);

    imageSet->SetAllShadeTables(table);
    return true;
}
