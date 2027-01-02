#ifndef GRUNTZ_DDRAWMGR_SHADETABLECACHE_H
#define GRUNTZ_DDRAWMGR_SHADETABLECACHE_H

#include <rva.h>

#include <DDrawMgr/ShadeMode.h>
#include <Enums.h>
#include <Wap32/Object.h>

class CFile;
class CString;

GZ_ENUM_CONST_BEGIN(FlashShadeRampDefaults)
    FLASH_SHADE_DARK_RAMP_STEPS = 32,
    FLASH_SHADE_BRIGHT_RAMP_STEPS = 32,
    FLASH_SHADE_START_PERCENT = 50,
    FLASH_SHADE_END_PERCENT = 200
GZ_ENUM_CONST_END(FlashShadeRampDefaults)

GZ_ENUM_CONST_BEGIN(FlashShadeChannelClamp)
    FLASH_SHADE_CHANNEL_BOOST = 16,
    FLASH_SHADE_CHANNEL_MAX = 255
GZ_ENUM_CONST_END(FlashShadeChannelClamp)

struct CShadeTable {
    b32 m_alloc;
    i32 m_size;

    union {
        u8* m_data;
        u16* m_lut16;
    };
    i32 m_key;

    u8* GetData() const {
        return m_data;
    }

    u16* Lut16() const {
        return m_lut16;
    }

    CShadeTable();
    ~CShadeTable();
    b32 Set(u32 size, i32 key = 0);
    void Free();

    b32 LoadFromFile(CString path, i32 key = 0);
    b32 LoadFromMem(u8* buf, u32 len, i32 key = 0);
    b32 ReadFrom(CFile* file, i32 key);
    b32 SaveToFile(CString path);
};

typedef CArray<CShadeTable*, CShadeTable*> CShadeTableArray;

class CShadeTableCache {
public:
    CShadeTableCache();
    ~CShadeTableCache();
    b32 Init();
    void FreeTables();

    CShadeTable*
    FlashTable(PALETTEENTRY* pal, i32 darkRampSteps, i32 brightRampSteps, i32 startPct, i32 endPct);
    CShadeTable* BrightRampTable(PALETTEENTRY* pal, i32 steps, i32 pct, i32 gamma, i32 baseArg);
    CShadeTable* ColorRampTable(PALETTEENTRY* pal, i32 steps, COLORREF color);
    CShadeTable* BlendTable(PALETTEENTRY* pal, i32 wRow, i32 wCol);
    CShadeTable* LumaSortTable(PALETTEENTRY* pal);
    CShadeTable* HueSortTable(PALETTEENTRY* pal);
    CShadeTable* AddFromFile(CString name);
    CShadeTable* AddFromBuffer(u8* data, i32 size);
    CShadeTable* Rgb444Table();
    CShadeTable* BrightenTable(float scale);
    CShadeTable* TintTable(COLORREF color);
    CShadeTable* Palette16Table(PALETTEENTRY* pal);
    CShadeTable* FindByKey(i32 key);
    void Remove(CShadeTable* t);

    static i32 __cdecl CompareLuma(const void* a, const void* b);

    static i32 __cdecl CompareHue(const void* a, const void* b);

    static i32 __cdecl FindNearestColor(PALETTEENTRY* pal, u8 r, u8 g, u8 b);

    b32 m_initialized;
    CShadeTableArray m_arr;
};

#endif // GRUNTZ_DDRAWMGR_SHADETABLECACHE_H
