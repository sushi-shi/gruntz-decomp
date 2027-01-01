#ifndef SBI_MENUITEM_H
#define SBI_MENUITEM_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SBI_Image.h>
#include <Gruntz/SbiMenuItemState.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>

#include <stddef.h>

class CImageSet;
class CWap;

class CSBI_MenuItem : public CSBI_Image {
public:
    CSBI_MenuItem() {
        m_kind = SBI_KIND_MENU_ITEM;
        m_state = MENUITEM_UNSET;
        m_frame = NULL;
        m_stateFrames = NULL;
    }

    virtual ~CSBI_MenuItem() OVERRIDE;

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
    ) OVERRIDE;

    b32 ResolveFrame(const char* key, i32 frameIndex);
    b32 SetState(SbiMenuItemState state, b32 playHighlightSound);
    b32 ClearMatchingState(SbiMenuItemState stateToClear);
    b32 ClearHighlight();

    SbiMenuItemState m_state;
    CImageSet* m_stateFrames;
};

RVA(0x001007d0, 0x7f)
inline CSBI_MenuItem::~CSBI_MenuItem() {
    Term();
}

#endif // SBI_MENUITEM_H
