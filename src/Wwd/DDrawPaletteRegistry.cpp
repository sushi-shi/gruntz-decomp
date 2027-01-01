#include <Wwd/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawPaletteRegistry.h>
#include <DDrawMgr/DDrawPaletteResource.h>
#include <Gruntz/MapStringToOb.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <Utils/MapTyped.h>
#include <Wap/Wap.h>

#include <string.h>

RVA(0x00165810, 0xa9)
void CDDrawPaletteRegistry::Term() {
    CObject* value = NULL;
    POSITION pos = m_palettesByName.GetStartPosition();
    CString key;
    while (pos != NULL) {
        m_palettesByName.GetNextAssoc(pos, key, value);
        if (value != NULL) {
            delete static_cast<CDDrawPaletteResource*>(value);
        }
    }
    m_palettesByName.RemoveAll();
    m_activePalette = NULL;
}

RVA(0x001658c0, 0xcc)
CDDrawPaletteResource*
CDDrawPaletteRegistry::LoadPalette(CRezItm* src, const char* key, i32 flags) {
    u8* data = src->Load();
    if (data == NULL) {
        return NULL;
    }
    CDDrawPaletteResource* palette =
        new CDDrawPaletteResource(m_palettesByName.GetCount(), m_world);
    if (!palette->CreatePaletteFromRgb(data, flags)) {
        src->UnLoad();
        if (palette != NULL) {
            delete palette;
        }
        return NULL;
    }
    src->UnLoad();
    char name[80];
    if (key != NULL) {
        strcpy(name, key);
    } else {
        strcpy(name, src->GetName());
    }
    m_palettesByName[name] = palette;
    return palette;
}

RVA(0x00165990, 0x77)
CDDrawPaletteResource*
CDDrawPaletteRegistry::CreatePaletteFromRgb(u8* data, const char* key, i32 flags) {
    CDDrawPaletteResource* palette =
        new CDDrawPaletteResource(m_palettesByName.GetCount(), m_world);
    if (!palette->CreatePaletteFromRgb(data, flags)) {
        if (palette != NULL) {
            delete palette;
        }
        return NULL;
    }
    m_palettesByName[key] = palette;
    return palette;
}

RVA(0x00165a10, 0x77)
CDDrawPaletteResource*
CDDrawPaletteRegistry::LoadPaletteFromFile(char* path, const char* key, i32 flags) {
    CDDrawPaletteResource* palette =
        new CDDrawPaletteResource(m_palettesByName.GetCount(), m_world);
    if (!palette->LoadPaletteFromFile(path, flags)) {
        if (palette != NULL) {
            delete palette;
        }
        return NULL;
    }
    m_palettesByName[key] = palette;
    return palette;
}

RVA(0x00165a90, 0xf4)
CDDrawPaletteResource*
CDDrawPaletteRegistry::LoadPaletteFromTrailingData(CRezItm* src, const char* key, i32 flags) {
    if (src->GetType() != IMGTAG_XCP) {
        return NULL;
    }
    u8* data = src->Load();
    if (data == NULL) {
        return NULL;
    }

    i32 length = static_cast<i32>(src->GetSize());
    CDDrawPaletteResource* palette =
        new CDDrawPaletteResource(m_palettesByName.GetCount(), m_world);
    // Retail bug: neither here nor after the success below is the file given back with UnLoad, as
    // LoadPalette does, so it stays in memory.
    if (!palette->CreatePaletteFromTrailingData(data, length, flags)) {
        if (palette != NULL) {
            delete palette;
        }
        return NULL;
    }

    char name[80];
    if (key != NULL) {
        strcpy(name, key);
    } else {
        strcpy(name, src->GetName());
    }
    m_palettesByName[name] = palette;
    return palette;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00165b90, 0xa9)
void CDDrawPaletteRegistry::ClearPalettes() {
    CObject* value = NULL;
    POSITION pos = m_palettesByName.GetStartPosition();
    CString key;
    while (pos != NULL) {
        m_palettesByName.GetNextAssoc(pos, key, value);
        if (value != NULL) {
            delete static_cast<CDDrawPaletteResource*>(value);
        }
    }
    m_palettesByName.RemoveAll();
    m_activePalette = NULL;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00165c40, 0xe7)
b32 CDDrawPaletteRegistry::RemovePalette(CObject* obj) {
    CDDrawPaletteResource* palette = static_cast<CDDrawPaletteResource*>(obj);
    if (m_activePalette == palette) {
        m_activePalette = NULL;
    }
    CObject* value = NULL;
    POSITION pos = m_palettesByName.GetStartPosition();
    CString key;
    while (pos != NULL) {
        m_palettesByName.GetNextAssoc(pos, key, value);
        if (value == obj) {
            m_palettesByName.RemoveKey(key);
            if (palette != NULL) {
                delete palette;
            }
            return true;
        }
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00165d30, 0x5f)
b32 CDDrawPaletteRegistry::RemovePaletteByName(const char* key) {
    CDDrawPaletteResource* palette = MapFind<CDDrawPaletteResource>(m_palettesByName, key);
    if (palette == NULL) {
        return false;
    }
    if (m_activePalette == palette) {
        m_activePalette = NULL;
    }
    m_palettesByName.RemoveKey(key);
    delete palette;
    return true;
}

RVA_COMPGEN(0x00165db0, 0x1e, ??_GCDDrawPaletteResource@@UAEPAXI@Z)

RVA_COMPGEN(0x00165dd0, 0x5b, ??1CDDrawPaletteResource@@UAE@XZ)
