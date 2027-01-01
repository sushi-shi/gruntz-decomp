#ifndef SRC_GRUNTZ_INITLEVEL_H
#define SRC_GRUNTZ_INITLEVEL_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/SetList.h>
#include <Ints.h>

class CWap;
class CRezDir;

GZ_ENUM_CONST_BEGIN(ObjectKeyPrefix)
    OBJECT_KEY_PREFIX_LENGTH = sizeof("OBJECTZ_") - 1
GZ_ENUM_CONST_END(ObjectKeyPrefix)

class CInitLevel {
public:
    RVA(0x00099ba0, 0x29)
    CInitLevel() {
        m_currentLevelIndex = 0;
    }
    ~CInitLevel();

    b32 Init(i32 index);
    b32 IsSameArea(i32 levelIndex);

    b32 LoadObjectResources(CWap* surfaceMgr, CRezDir* src);
    b32 LoadObjectImages(CWap* surfaceMgr, CRezDir* src);
    b32 LoadObjectSounds(CWap* surfaceMgr, CRezDir* src);
    b32 LoadObjectAnis(CWap* surfaceMgr, CRezDir* src);

    b32 InitLevel1();
    b32 InitLevel2();
    b32 InitLevel3();
    b32 InitLevel4();
    b32 InitLevel5();
    b32 InitLevel6();
    b32 InitLevel7();
    b32 InitLevel8();
    b32 InitLevel9();
    b32 InitLevel10();
    b32 InitLevel11();
    b32 InitLevel12();
    b32 InitLevel13();
    b32 InitLevel14();
    b32 InitLevel15();
    b32 InitLevel16();
    b32 InitLevel17();
    b32 InitLevel18();
    b32 InitLevel19();
    b32 InitLevel20();
    b32 InitLevel21();
    b32 InitLevel22();
    b32 InitLevel23();
    b32 InitLevel24();
    b32 InitLevel25();
    b32 InitLevel26();
    b32 InitLevel27();
    b32 InitLevel28();
    b32 InitLevel29();
    b32 InitLevel30();
    b32 InitLevel31();
    b32 InitLevel32();
    b32 InitLevel33();
    b32 InitLevel34();
    b32 InitLevel35();
    b32 InitLevel36();
    b32 InitLevel37();
    b32 InitLevel38();
    b32 InitLevel39();
    b32 InitLevel40();

private:
    friend b32 InitLevel(i32 levelIndex);

    void Clear();

public:
    i32 m_currentLevelIndex;
    CSetList m_objectResources;
};

extern CInitLevel g_initLevel;
extern CInitLevel* g_pInitLevel;

#endif // SRC_GRUNTZ_INITLEVEL_H
