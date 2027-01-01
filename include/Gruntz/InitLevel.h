#ifndef SRC_GRUNTZ_INITLEVEL_H
#define SRC_GRUNTZ_INITLEVEL_H

#include <rva.h>

#include <Gruntz/SpawnList.h>
#include <Ints.h>

class CWap;
class CRezDir;

class CInitLevel {
public:
    CInitLevel();

    void Reset();

    i32 Init(i32 index);

    b32 IsSameArea(i32 levelIndex);

    ~CInitLevel();

    i32 LoadObjectResources(CWap* surfaceMgr, CRezDir* src);
    i32 LoadObjectImages(CWap* surfaceMgr, CRezDir* src);
    i32 LoadObjectSounds(CWap* surfaceMgr, CRezDir* src);
    i32 LoadObjectAnis(CWap* surfaceMgr, CRezDir* src);

    i32 InitLevel1();
    i32 InitLevel2();
    i32 InitLevel3();
    i32 InitLevel4();
    i32 InitLevel5();
    i32 InitLevel6();
    i32 InitLevel7();
    i32 InitLevel8();
    i32 InitLevel9();
    i32 InitLevel10();
    i32 InitLevel11();
    i32 InitLevel12();
    i32 InitLevel13();
    i32 InitLevel14();
    i32 InitLevel15();
    i32 InitLevel16();
    i32 InitLevel17();
    i32 InitLevel18();
    i32 InitLevel19();
    i32 InitLevel20();
    i32 InitLevel21();
    i32 InitLevel22();
    i32 InitLevel23();
    i32 InitLevel24();
    i32 InitLevel25();
    i32 InitLevel26();
    i32 InitLevel27();
    i32 InitLevel28();
    i32 InitLevel29();
    i32 InitLevel30();
    i32 InitLevel31();
    i32 InitLevel32();
    i32 InitLevel33();
    i32 InitLevel34();
    i32 InitLevel35();
    i32 InitLevel36();
    i32 InitLevel37();
    i32 InitLevel38();
    i32 InitLevel39();
    i32 InitLevel40();

    i32 m_currentLevelIndex;
    CResourceNameList m_objectResources;
};

extern CInitLevel g_areaMgr;
extern CInitLevel* g_pAreaMgr;

#endif // SRC_GRUNTZ_INITLEVEL_H
