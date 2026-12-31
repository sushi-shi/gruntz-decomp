#ifndef GRUNTZ_SBI_IMAGESET_H
#define GRUNTZ_SBI_IMAGESET_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SBI_Image.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>

#include <stddef.h>

class CImageSet;

class CSBI_ImageSet : public CSBI_Image {
public:
    CSBI_ImageSet();
    virtual ~CSBI_ImageSet() OVERRIDE;

    virtual b32 SerializeFields(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, i32 payload)
        OVERRIDE;
    virtual void Reset() OVERRIDE;
    virtual b32 Refresh(i32 deltaMs) OVERRIDE;
    virtual b32 Render() OVERRIDE;
    virtual b32 SetupImage(
        CStatusBarMgr* owner,
        CGameWorld* world,
        SbiCommandId cmd,
        StatusBarTab tab,
        RECT rc,
        const char* key,
        i32 frameIndex,
        i32 unused
    ) OVERRIDE;

    virtual void SetFrameIndex(i32 frameIndex);

    CImageSet* GetFrameSet() const {
        return m_frameSet;
    }

    CImageSet* m_frameSet;
    i32 m_frameIndex;
};

inline CSBI_ImageSet::CSBI_ImageSet() {
    m_kind = SBI_KIND_IMAGE_SET;
    m_frameSet = NULL;
}

RVA(0x00102000, 0x7f)
inline CSBI_ImageSet::~CSBI_ImageSet() {
    Reset();
}

#endif // GRUNTZ_SBI_IMAGESET_H
