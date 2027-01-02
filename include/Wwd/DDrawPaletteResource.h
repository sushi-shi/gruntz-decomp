#ifndef GRUNTZ_DDRAWMGR_DDRAWPALETTERESOURCE_H
#define GRUNTZ_DDRAWMGR_DDRAWPALETTERESOURCE_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>
#include <Wap32/WapObj.h>

#include <stddef.h>

class CWap;

struct CDDPalette; // The class key is ABI-significant in MSVC mangling.

GZ_ENUM_CONST_BEGIN(PaletteResourceFlag)
    PALETTE_RESOURCE_IDENTITY = 0x1
GZ_ENUM_CONST_END(PaletteResourceFlag)

struct CDDrawPaletteResource : public CWapObj {
    CDDPalette* m_palette;

    CDDrawPaletteResource() {}

    CDDrawPaletteResource(i32 id, class CWap* owner) : CWapObj(owner, id, 0, CWapObj::NO_SEED) {
        m_palette = NULL;
    }

    virtual ~CDDrawPaletteResource() OVERRIDE {
        Term();
    }
    RVA(0x00165d90, 0xb)
    virtual i32 IsValid() OVERRIDE {
        return m_palette != NULL;
    }

    virtual void Term() OVERRIDE;
    RVA(0x00165da0, 0x6)
    virtual unsigned long GetType() OVERRIDE {
        return CLASSID_PALETTE_RESOURCE;
    }

    virtual i32 CreatePaletteFromEntries(PALETTEENTRY* entries, i32 flag);
    virtual i32 CreatePaletteFromRgb(u8* data, i32 flag);
    virtual i32 LoadPaletteFromFile(char* path, i32 flag);
    virtual i32 CreatePaletteFromTrailingData(void* data, i32 size, i32 flag);
    virtual i32 ApplyToFrontSurface();
};

#endif // GRUNTZ_DDRAWMGR_DDRAWPALETTERESOURCE_H
