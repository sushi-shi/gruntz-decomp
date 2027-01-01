#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawWorkerRegistry.h>

#include <DDrawMgr/DDrawWorker.h>
#include <DDrawMgr/DDSurface.h>
#include <Gruntz/MapStringToOb.h>
#include <Gruntz/StateId.h>
#include <Gruntz/String.h>
#include <Image/CImage.h>
#include <Image/ImageSet.h>
#include <RezMgr/rezmgr.h>
#include <Wap32/WapObjInline.h>

#include <ddraw.h>
#include <new>
#include <stdio.h>
#include <string.h>

// API-forced: the map hands out a stored image set through the caller's own pointer.
static inline BOOL MapLookup(CMapStringToOb& map, LPCTSTR key, CImageSet*& out) {
    return map.Lookup(key, reinterpret_cast<CObject*&>(out));
}

// API-forced: as the lookup.
static inline void MapGetNext(CMapStringToOb& map, POSITION& pos, CString& key, CImageSet*& out) {
    map.GetNextAssoc(pos, key, reinterpret_cast<CObject*&>(out));
}

RVA(0x00154aa0, 0x20)
b32 CImageSetRegistry::IsReady() {
    memset(&g_bltFx, 0, sizeof(g_bltFx));
    g_bltFx.dwSize = sizeof(DDBLTFX);
    return true;
}

RVA(0x00154ac0, 0x12)
void CImageSetRegistry::Unload() {
    ClearImageSets();
    g_resourceInstallActive = false;
    g_surfaceColorKey = 0;
}

RVA(0x00154ae0, 0xfc)
CImage* CImageSetRegistry::InsertFrameByKey(CRezItm* rec, const char* key, i32 index, i32 mode) {
    CImageSet* imageSet = NULL;
    MapLookup(m_imageSetsByName, key, imageSet);
    if (imageSet == NULL) {
        imageSet = new CImageSet(m_world, m_imageSetsByName.GetCount());
        if (!imageSet->SetKey(key)) {
            delete imageSet;
            return NULL;
        }
        m_imageSetsByName.SetAt(key, imageSet);
    }
    return imageSet->InsertFrame(rec, index, mode);
}

RVA(0x00154be0, 0xfc)
CImage* CImageSetRegistry::LoadFrameByKey(char* path, const char* key, i32 index, b32 keyed) {
    CImageSet* imageSet = NULL;
    MapLookup(m_imageSetsByName, key, imageSet);
    if (imageSet == NULL) {
        imageSet = new CImageSet(m_world, m_imageSetsByName.GetCount());
        if (!imageSet->SetKey(key)) {
            delete imageSet;
            return NULL;
        }
        m_imageSetsByName.SetAt(key, imageSet);
    }
    return imageSet->LoadFrame(path, index, keyed);
}

RVA(0x00154ce0, 0x101)
CImage* CImageSetRegistry::CreateDescriptorFrameByKey(
    PidHeader* desc,
    FileImageFormat mode,
    const char* key,
    i32 index,
    u32 size
) {
    CImageSet* imageSet = NULL;
    MapLookup(m_imageSetsByName, key, imageSet);
    if (imageSet == NULL) {
        imageSet = new CImageSet(m_world, m_imageSetsByName.GetCount());
        if (!imageSet->SetKey(key)) {
            delete imageSet;
            return NULL;
        }
        m_imageSetsByName.SetAt(key, imageSet);
    }
    return imageSet->CreateDescriptorFrame(desc, mode, index, size);
}

RVA(0x00154df0, 0x101)
CImage* CImageSetRegistry::CreateBlankFrameByKey(
    i32 width,
    i32 height,
    const char* key,
    i32 index,
    b32 keyed
) {
    CImageSet* imageSet = NULL;
    MapLookup(m_imageSetsByName, key, imageSet);
    if (imageSet == NULL) {
        imageSet = new CImageSet(m_world, m_imageSetsByName.GetCount());
        if (!imageSet->SetKey(key)) {
            delete imageSet;
            return NULL;
        }
        m_imageSetsByName.SetAt(key, imageSet);
    }
    return imageSet->CreateBlankFrame(width, height, index, keyed);
}

RVA(0x00154f00, 0x1b)
CImage*
CImageSetRegistry::LoadFrameForImageSet(char* path, CImageSet* imageSet, i32 index, b32 keyed) {
    return imageSet->LoadFrame(path, index, keyed);
}

RVA(0x00154f20, 0x1b)
CImage*
CImageSetRegistry::InsertFrameForImageSet(CRezItm* rec, CImageSet* imageSet, i32 index, i32 mode) {
    return imageSet->InsertFrame(rec, index, mode);
}

RVA(0x00154f40, 0x20)
CImage* CImageSetRegistry::CreateDescriptorFrameForImageSet(
    PidHeader* desc,
    FileImageFormat mode,
    CImageSet* imageSet,
    i32 index,
    u32 size
) {
    return imageSet->CreateDescriptorFrame(desc, mode, index, size);
}

RVA(0x00154f60, 0x20)
CImage* CImageSetRegistry::CreateBlankFrameForImageSet(
    i32 width,
    i32 height,
    CImageSet* imageSet,
    i32 index,
    b32 keyed
) {
    return imageSet->CreateBlankFrame(width, height, index, keyed);
}

RVA(0x00154f80, 0x1d5)
i32 CImageSetRegistry::LoadImageSetsFromTree(
    CRezDir* dir,
    const char* name,
    const char* separator
) {
    char* buf = new char[256];
    i32 count = 0;
    if (buf == NULL) {
        return count;
    }
    buf[0] = 0;
    CRezDir* subDir = dir->GetFirstSubDir();
    while (subDir != NULL) {
        if (name != NULL && *name != 0) {
            sprintf(buf, "%s%s%s", name, separator, subDir->GetDirName());
        } else {
            strcpy(buf, subDir->GetDirName());
        }
        count += LoadImageSetsFromTree(subDir, buf, separator);
        subDir = dir->GetNextSubDir(subDir);
    }
    if (name != NULL && *name != 0) {
        CImageSet* imageSet = NULL;
        MapLookup(m_imageSetsByName, name, imageSet);
        if (imageSet == NULL) {
            imageSet = new CImageSet(m_world, m_imageSetsByName.GetCount());
            if (!imageSet->SetKey(name)) {
                delete imageSet;
                return 0;
            }
            m_imageSetsByName.SetAt(name, imageSet);
        }
        imageSet->BuildFramesFromArchive(dir);
        if (imageSet->m_frames.GetSize() == 0) {
            RemoveByKey(name);
        } else {
            ++count;
        }
    }
    delete[] buf;
    return count;
}

RVA(0x00155160, 0x11e)
i32 CImageSetRegistry::ReloadImageSetsFromTree(
    CRezDir* dir,
    const char* name,
    const char* separator
) {
    char* buf = new char[256];
    i32 count = 0;
    CRezDir* subDir = dir->GetFirstSubDir();
    while (subDir != NULL) {
        if (name != NULL && *name != 0) {
            sprintf(buf, "%s%s%s", name, separator, subDir->GetDirName());
        } else {
            strcpy(buf, subDir->GetDirName());
        }
        i32 reloaded = ReloadImageSetsFromTree(subDir, buf, separator);
        if (reloaded < 0) {
            delete[] buf;
            return -1;
        }
        count += reloaded;
        subDir = dir->GetNextSubDir(subDir);
    }
    if (name != NULL && *name != 0) {
        CImageSet* imageSet = NULL;
        MapLookup(m_imageSetsByName, name, imageSet);
        if (imageSet != NULL) {
            if (imageSet->ReloadFramesFromArchive(dir) == -1) {
                delete[] buf;
                return -1;
            }
            if (imageSet->m_frames.GetSize() > 0) {
                ++count;
            }
        }
    }
    delete[] buf;
    return count;
}

RVA(0x00155280, 0x22)
void CImageSetRegistry::RemoveImageSet(CImageSet* imageSet) {
    if (imageSet != NULL) {
        m_imageSetsByName.RemoveKey(imageSet->GetName());
        delete imageSet;
    }
}

RVA(0x001552b0, 0xa2)
void CImageSetRegistry::ClearImageSets() {
    CImageSet* imageSet = NULL;
    POSITION pos = m_imageSetsByName.GetStartPosition();
    CString key;
    while (pos != NULL) {
        MapGetNext(m_imageSetsByName, pos, key, imageSet);
        delete imageSet;
    }
    m_imageSetsByName.RemoveAll();
}

RVA(0x00155360, 0xf8)
i32 CImageSetRegistry::RemoveWithPrefix(const char* prefix, const char* separator) {
    CString match(prefix);
    match += separator;
    i32 len = match.GetLength();
    CString key;
    CImageSet* imageSet = NULL;
    POSITION pos = m_imageSetsByName.GetStartPosition();
    i32 n = 0;
    while (pos != NULL) {
        MapGetNext(m_imageSetsByName, pos, key, imageSet);
        if (strncmp(key, match, len) == 0) {
            m_imageSetsByName.RemoveKey(key);
            delete imageSet;
            ++n;
        }
    }
    return n;
}

RVA(0x00155460, 0xe2)
i32 CImageSetRegistry::GetMemoryUsageByPrefix(const char* prefix, b32 raw) {
    POSITION pos = m_imageSetsByName.GetStartPosition();
    i32 total = 0;
    CImageSet* imageSet = NULL;
    CString key;
    while (pos != NULL) {
        imageSet = NULL;
        MapGetNext(m_imageSetsByName, pos, key, imageSet);
        if (imageSet != NULL) {
            if (prefix == NULL || *prefix == 0) {
                total += imageSet->GetMemoryUsage(raw);
            } else if (strncmp(key, prefix, strlen(prefix)) == 0) {
                total += imageSet->GetMemoryUsage(raw);
            }
        }
    }
    return total;
}

RVA(0x00155550, 0xdc)
b32 CImageSetRegistry::HasWithPrefix(const char* prefix) {
    i32 len = strlen(prefix);
    CString key;
    CImageSet* imageSet = NULL;
    POSITION pos = m_imageSetsByName.GetStartPosition();
    while (pos != NULL) {
        MapGetNext(m_imageSetsByName, pos, key, imageSet);
        if (strncmp(key, prefix, len) == 0) {
            return true;
        }
    }
    return false;
}

RVA(0x00155630, 0xc5)
b32 CImageSetRegistry::FindFrameIdentity(CImage* frame, char* outName, i32* outIndex) {
    if (frame == NULL) {
        return false;
    }
    CString key;
    CImageSet* imageSet = NULL;
    POSITION pos = m_imageSetsByName.GetStartPosition();
    while (pos != NULL) {
        MapGetNext(m_imageSetsByName, pos, key, imageSet);
        if (imageSet != NULL && imageSet->FindFrame(frame, outName, outIndex)) {
            return true;
        }
    }
    return false;
}

RVA_COMPGEN(0x00155720, 0x1e, ??_GCWapObj@@UAEPAXI@Z)
RVA_COMPGEN(0x00155780, 0x1e, ??_GCImageSet@@UAEPAXI@Z)
