#ifndef GRUNTZ_WAP_IMAGESET_H
#define GRUNTZ_WAP_IMAGESET_H

#include <rva.h>

#include <DDrawMgr/DDSurface.h>
#include <Enums.h>
#include <Ints.h>
#include <ShadeTable/ShadeTableCache.h>
#include <Wap/CImage.h>
#include <Wap32/WapObj.h>

#include <stddef.h>
#include <string.h>

struct PidHeader;
class CImage;

class CRezDir;
class CRezItm;
class CWap;

GZ_ENUM_CONST_BEGIN(ImageReloadResult)
    IMAGE_RELOAD_FAILED = -1
GZ_ENUM_CONST_END(ImageReloadResult)

class CImageSet : public CWapObj {
public:
    CImageSet(CWap* owner, i32 id) : CWapObj(owner, id, 0) {
        m_minIndex = 99999;
        m_maxIndex = 0;
    }
    virtual ~CImageSet() OVERRIDE;

    RVA(0x00155750, 0x16)
    virtual b32 IsValid() OVERRIDE {
        if (m_world != NULL && m_id != WAPOBJ_ID_NONE) {
            return true;
        }
        return false;
    }

    virtual void Term() OVERRIDE;
    RVA(0x00155770, 0x6)
    virtual unsigned long GetType() OVERRIDE {
        return CLASSID_IMAGE_SET;
    }

    virtual i32 SetName(const char* key);
    virtual i32 LoadFramesFromDir(CRezDir* tab);

    virtual CImage* CreateBlankFrame(i32 width, i32 height, i32 index, b32 keyed);
    virtual CImage*
    CreateDescriptorFrame(PidHeader* desc, FileImageFormat mode, i32 index, u32 size);
    virtual CImage* LoadFrame(char* path, i32 index, b32 keyed);

    virtual CImage* InsertFrame(class CRezItm* rec, i32 n, b32 keyed);
    virtual i32 ReloadFramesFromDir(CRezDir* tab);

    virtual b32 ReloadFrame(CRezItm* rec, i32 n, b32 keyed);

    i32 SetAllShadeModes(ShadeMode mode);
    i32 SetAllShadeTables(CShadeTable* shadeTable);
    i32 SetAllLightLevels(i32 value);
    ShadeMode GetFirstFrameShadeMode();
    i32 GetFirstFrameLightLevel();
    i32 GetMemoryUsage(i32 raw);
    b32 FindFrame(CImage* frame, char* outName, i32* outIndex);

    const char* GetName() const {
        return m_name;
    }

    i32 GetMinIndex() const {
        return m_minIndex;
    }

    i32 GetMaxIndex() const {
        return m_maxIndex;
    }

    RVA(0x0015cc30, 0x1e)
    CImage* GetAt(i32 index) {
        if (index < m_minIndex || index > m_maxIndex) {
            return NULL;
        }

        return static_cast<CImage*>(m_frames.GetAt(index));
    }

    CWap* Owner() const {
        return GetWorld();
    }

    void AddFrameAt(CObject* elem, i32 index);

    CObArray m_frames;
    char m_name[0x40];

    i32 m_minIndex;
    i32 m_maxIndex;
};

RVA(0x001557a0, 0x68)
inline CImageSet::~CImageSet() {
    Term();
}

RVA(0x00155810, 0x23)
inline i32 CImageSet::SetName(const char* src) {
    strncpy(m_name, src, 0x3f);
    m_name[0x3f] = 0;
    return 1;
}

// Caller-shape fallbacks for sites where VC5 cannot preserve the GetAt expansion.
#define IMAGE_SET_FRAME_AT_UNCHECKED(imageSet, index)                                              \
    static_cast<CImage*>(imageSet->m_frames.GetAt(index))

#endif // GRUNTZ_WAP_IMAGESET_H
