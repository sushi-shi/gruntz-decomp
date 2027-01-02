#ifndef GRUNTZ_GRUNTZ_LIGHTMGR_H
#define GRUNTZ_GRUNTZ_LIGHTMGR_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/LightFxColor.h>
#include <Ints.h>

#include <stddef.h>
#include <string.h>

GZ_ENUM_FORWARD(ShadeMode);

struct CShadeTable;

class CShadeTableCache;
struct CShadeTable;
struct CGameRegistry;
class CWap;
class CImageSet;

class CLightMgr {
public:
    CLightMgr();
    ~CLightMgr();

    b32 Init(class CGruntzMgr* gameMgr, unsigned long flags);

    void Term();

    b32 ApplyShadeTable(CImageSet* imageSet, i32 tableIndex, ShadeMode mode);

    CShadeTable* GetShadeTable(i32 tableIndex) const {
        return m_tables[tableIndex];
    }

    unsigned long m_flags;
    class CGruntzMgr* m_gameMgr;
    CWap* m_world;

    CShadeTableCache* m_cache;
    CShadeTable* m_greyTable;
    CShadeTable* m_tables[LMCT_COUNT];
};

inline CLightMgr::CLightMgr() {
    m_gameMgr = NULL;
    m_world = NULL;
    m_cache = NULL;
    m_greyTable = NULL;
    memset(m_tables, 0, sizeof(m_tables));
}

inline CLightMgr::~CLightMgr() {
    Term();
}

#endif // GRUNTZ_GRUNTZ_LIGHTMGR_H
