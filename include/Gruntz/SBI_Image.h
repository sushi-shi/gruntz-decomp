#ifndef GRUNTZ_SBI_IMAGE_H
#define GRUNTZ_SBI_IMAGE_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/StatusBarItem.h>
#include <Ints.h>
#include <MakeRect.h>

#include <stddef.h>

class CWap;
class CGruntzStatusBar;
class CImage;

class CSBI_RectOnly : public CStatusBarItem {
public:
    CSBI_RectOnly();
    virtual ~CSBI_RectOnly() OVERRIDE;

    virtual b32 Init(
        CGruntzStatusBar* owner,
        CWap* world,
        i32 cmd,
        i32 tab,
        CRect rc,
        const char* key,
        i32 frameIndex
    ) OVERRIDE;
    virtual void Term() OVERRIDE;
    virtual b32 Update(unsigned long deltaMs) OVERRIDE;
};

RVA(0x00100700, 0x55)
inline CSBI_RectOnly::~CSBI_RectOnly() {
    Term();
}

class CSBI_Image : public CSBI_RectOnly {
public:
    CSBI_Image();
    virtual ~CSBI_Image() OVERRIDE;

    virtual b32 SerializeFields(CArchiver* ar, SerialMode mode, LogicTypeId typeId, i32 payload)
        OVERRIDE;
    virtual void Term() OVERRIDE;
    virtual b32 Update(unsigned long deltaMs) OVERRIDE;
    virtual b32 Draw() OVERRIDE;

    virtual b32 Init(
        CGruntzStatusBar* owner,
        CWap* world,
        i32 cmd,
        i32 tab,
        CRect rc,
        const char* key,
        i32 frameIndex,
        unsigned long unused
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
    Term();
}

inline CSBI_Image::CSBI_Image() {
    m_kind = SBI_KIND_IMAGE;
    m_frame = NULL;
}

#endif // GRUNTZ_SBI_IMAGE_H
