#ifndef GRUNTZ_DDRAWMGR_DDRAWWORKERREGISTRY_H
#define GRUNTZ_DDRAWMGR_DDRAWWORKERREGISTRY_H

#include <rva.h>

#include <DDrawMgr/DDSurface.h>
#include <Gruntz/StateId.h>
#include <Ints.h>
#include <Wap32/WapObj.h>

class CImage;
class CImageSet;
struct PidHeader;
class CRezDir;
class CRezItm;
class CRezMgr;

// @identity-TODO: original class spelling is unavailable; runtime class is inherited.
class CImageSetRegistry : public CWapObj {
public:
    CImageSetRegistry(CWap* owner);

    virtual ~CImageSetRegistry() OVERRIDE;
    virtual b32 IsValid() OVERRIDE;
    virtual b32 IsReady() OVERRIDE;
    virtual void Unload() OVERRIDE;
    virtual unsigned long GetType() OVERRIDE;

    virtual CImage*
    CreateBlankFrameByKey(i32 width, i32 height, const char* key, i32 index, b32 keyed);
    virtual CImage*
    CreateBlankFrameForImageSet(i32 width, i32 height, CImageSet* imageSet, i32 index, b32 keyed);

    virtual CImage* CreateDescriptorFrameForImageSet(
        PidHeader* desc,
        FileImageFormat mode,
        CImageSet* imageSet,
        i32 index,
        u32 size
    );

    virtual CImage* CreateDescriptorFrameByKey(
        PidHeader* desc,
        FileImageFormat mode,
        const char* key,
        i32 index,
        u32 size
    );

    virtual CImage* InsertFrameForImageSet(CRezItm* rec, CImageSet* imageSet, i32 index, i32 mode);

    virtual CImage* InsertFrameByKey(CRezItm* rec, const char* key, i32 index, i32 mode);

    virtual CImage* LoadFrameForImageSet(char* path, CImageSet* imageSet, i32 index, b32 keyed);
    virtual CImage* LoadFrameByKey(char* path, const char* key, i32 index, b32 keyed);

    virtual i32 LoadImageSetsFromDirectory(CRezMgr* parser, const char* key);

    virtual i32 LoadImageSetsFromTree(CRezDir* tree, const char* name, const char* separator);

    virtual i32 ReloadImageSetsFromTree(CRezDir* tree, const char* name, const char* separator);

    virtual void RemoveImageSet(CImageSet* imageSet);
    virtual void RemoveByKey(const char* key);
    virtual void ClearImageSets();

    CMapStringToOb m_imageSetsByName;

    i32 RemoveWithPrefix(const char* prefix, const char* separator);

    i32 GetMemoryUsageByPrefix(const char* prefix, b32 raw);
    b32 HasWithPrefix(const char* prefix);

    b32 FindFrameIdentity(CImage* frame, char* outName, i32* outIndex);
};

#endif // GRUNTZ_DDRAWMGR_DDRAWWORKERREGISTRY_H
