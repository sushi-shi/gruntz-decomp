#ifndef GRUNTZ_SBI_IMAGE_H
#define GRUNTZ_SBI_IMAGE_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/StatusBarItem.h>
#include <Ints.h>
#include <MakeRect.h>

#include <stddef.h>

class CGameWorld;
class CStatusBarMgr;
class CImage;

class CSBI_RectOnly : public CStatusBarItem {
public:
    CSBI_RectOnly();
    virtual ~CSBI_RectOnly() OVERRIDE;

    virtual i32 Setup(
        CStatusBarMgr* owner,
        CGameWorld* host,
        SbiCommandId cmd,
        StatusBarTab tab,
        RECT rc,
        const char* key,
        i32 unusedFrame
    ) OVERRIDE;
    virtual void Reset() OVERRIDE;
    virtual i32 Refresh(i32 deltaMs) OVERRIDE;
};

RVA(0x00100700, 0x55)
inline CSBI_RectOnly::~CSBI_RectOnly() {
    Reset();
}

class CSBI_Image : public CSBI_RectOnly {
public:
    CSBI_Image();
    virtual ~CSBI_Image() OVERRIDE;

    virtual i32 SerializeFields(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, i32 payload)
        OVERRIDE;
    virtual void Reset() OVERRIDE;
    virtual i32 Refresh(i32 deltaMs) OVERRIDE;
    virtual i32 Render() OVERRIDE;

    virtual i32 SetupImage(
        CStatusBarMgr* owner,
        CGameWorld* host,
        SbiCommandId cmd,
        StatusBarTab tab,
        RECT rc,
        const char* key,
        i32 frame,
        i32 extra
    );

    void SetFrame(CImage* frame) {
        m_frame = frame;
    }

    CImage* m_frame;
};

RVA(0x00101fa0, 0x1b)
inline CSBI_RectOnly::CSBI_RectOnly() {
    m_kind = SBI_KIND_RECT_ONLY;
}

RVA(0x00100870, 0x6a)
inline CSBI_Image::~CSBI_Image() {
    Reset();
}

inline CSBI_Image::CSBI_Image() {
    m_kind = SBI_KIND_IMAGE;
    m_frame = NULL;
}

#endif // GRUNTZ_SBI_IMAGE_H
