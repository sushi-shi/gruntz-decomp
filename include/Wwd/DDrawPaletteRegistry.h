#ifndef GRUNTZ_DDRAWMGR_DDRAWPALETTEREGISTRY_H
#define GRUNTZ_DDRAWMGR_DDRAWPALETTEREGISTRY_H

#include <rva.h>

#include <DDrawMgr/DDrawPaletteResource.h>
#include <Gruntz/MapStringToOb.h>
#include <Ints.h>
#include <RezMgr/rezmgr.h>
#include <Wap32/WapObj.h>

#include <stddef.h>

class CDDrawPaletteRegistry : public CWapObj {
public:
    CDDrawPaletteRegistry(CWap* owner);
    virtual i32 IsValid() OVERRIDE;
    virtual i32 Init() OVERRIDE;
    virtual void Term() OVERRIDE;

    virtual unsigned long GetType() OVERRIDE;
    virtual CDDrawPaletteResource* LoadPalette(CRezItm* src, const char* key, i32 flags);

    virtual CDDrawPaletteResource* CreatePaletteFromRgb(u8* data, const char* key, i32 flags);
    virtual CDDrawPaletteResource* LoadPaletteFromFile(char* path, const char* key, i32 flags);

    virtual CDDrawPaletteResource*
    LoadPaletteFromTrailingData(CRezItm* src, const char* key, i32 flags);
    virtual ~CDDrawPaletteRegistry() OVERRIDE;

    CMapStringToOb m_palettesByName;
    CMapStringToOb m_unusedMap1;
    CMapStringToOb m_unusedMap2;

    CDDrawPaletteResource* m_activePalette;

    void ClearPalettes();
    i32 RemovePalette(CObject* obj);
    i32 RemovePaletteByName(const char* key);
};

#endif // GRUNTZ_DDRAWMGR_DDRAWPALETTEREGISTRY_H
