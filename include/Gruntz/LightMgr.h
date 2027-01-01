#ifndef GRUNTZ_GRUNTZ_LIGHTMGR_H
#define GRUNTZ_GRUNTZ_LIGHTMGR_H

#include <rva.h>

#include <Enums.h>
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

    i32 Init(class CGruntzMgr* gameMgr, unsigned long owner);

    void Term();

    i32 ApplyShadeTable(CImageSet* imageSet, i32 tableIndex, ShadeMode mode);

    CShadeTable* GetShadeTable(i32 tableIndex) const {
        return m_tables[tableIndex];
    }

    // @identity-TODO: a number (the second parameter of Init is an unsigned long); callers pass 0.
    unsigned long m_owner;
    class CGruntzMgr* m_gameMgr;
    CWap* m_world;

    CShadeTableCache* m_cache;
    CShadeTable* m_greyTable;
    CShadeTable* m_tables[10];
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

void SetDefaultShadeTable(CShadeTable* v, ShadeMode mode);

#endif // GRUNTZ_GRUNTZ_LIGHTMGR_H
