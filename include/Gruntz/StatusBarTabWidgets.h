#ifndef GRUNTZ_STATUSBARTABWIDGETS_H
#define GRUNTZ_STATUSBARTABWIDGETS_H

#include <rva.h>

#include <DDrawMgr/ddrawmgr.h>
#include <Gruntz/GruntPaletteTable.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SBI_Image.h>
#include <Gruntz/SBI_ImageSet.h>
#include <Gruntz/SBI_MenuItem.h>
#include <Gruntz/SbiConfig.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SmallIconFrame.h>
#include <Gruntz/StatusBarItem.h>
#include <Gruntz/Timer.h>
#include <Ints.h>
#include <MakeRect.h>
#include <Wap/CImage.h>
#include <Wap/ImageSet.h>
#include <Wap/ImageSetMgr.h>
#include <Wap/Wap.h>
#include <Wwd/PageMgr.h>
#include <Wwd/VirtPage.h>

#include <stddef.h>

class CDirectDrawSurface;
class CDDrawShadeBlit;
class CArchiver;
class CWap;
class CImage;
class CImageSet;
class CGruntzStatusBar;
struct CShadeTable;

class CSBI_WarlordHead : public CSBI_ImageSet {
public:
    CSBI_WarlordHead() {
        m_kind = SBI_KIND_WARLORD_HEAD;
        m_frameSet = NULL;
    }

    RVA(0x00104a00, 0x94)
    virtual ~CSBI_WarlordHead() OVERRIDE {
        Term();
    }

    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) OVERRIDE;
    virtual i32 Draw() OVERRIDE;

    virtual i32 Init(
        CGruntzStatusBar* owner,
        CWap* host,
        i32 cmd,
        i32 tab,
        CRect rc,
        const char* key,
        i32 frame,
        unsigned long extra
    ) OVERRIDE;

    i32 SetHeadShading(ShadeMode shadeMode, CShadeTable* shadeTable);

    i32 SetState(i32 state);

    i32 m_displayState;
};

GZ_ENUM_CONST_BEGIN(SelectedBarFrame)
    SELECTED_BAR_NONE = -1,
    SELECTED_BAR_FIRST = 1,
    SELECTED_BAR_LAST = 10
GZ_ENUM_CONST_END(SelectedBarFrame)

class CSBI_StatzTabGruntBar : public CStatusBarItem {
public:
    CSBI_StatzTabGruntBar() {
        m_kind = SBI_KIND_STATZ_TAB_GRUNT_BAR;
        m_healthIconImage = NULL;
        m_toolIconImage = NULL;
        m_toyIconImage = NULL;
        m_groupIconImage = NULL;
        m_iconFrames = NULL;
        m_healthBackgroundImage = NULL;
        m_toolBackgroundImage = NULL;
        m_toyBackgroundImage = NULL;
        m_groupBackgroundImage = NULL;
        m_toyIconIndex = SMALLICON_NONE;
        m_toolIconIndex = SMALLICON_NONE;
        m_healthIconIndex = SMALLICON_NONE;
        m_groupMarker = 0;
        m_selectionFrames = NULL;
        m_selectionFrameIndex = SELECTED_BAR_NONE;
        m_selectionImage = NULL;
    }

    RVA(0x00104b00, 0x55)
    virtual ~CSBI_StatzTabGruntBar() OVERRIDE {
        Term();
    }

    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) OVERRIDE;
    virtual void Term() OVERRIDE;
    virtual i32 Update(unsigned long deltaMs) OVERRIDE;
    virtual i32 Draw() OVERRIDE;

    i32 Init(
        CGruntzStatusBar* owner,
        CWap* host,
        i32 cmd,
        i32 tab,
        CRect rect,
        const char* iconSetName,
        i32 playerIndex,
        i32 unitIndex,
        b32 showSelectionGroup
    );

    i32 SetImages();
    static b32
    UpdateIconImage(CImageSet* const& frames, i32 frameIndex, i32& previousIndex, CImage*& image) {
        if (previousIndex == frameIndex) {
            return false;
        }
        image = frames->GetAt(frameIndex);
        previousIndex = frameIndex;
        return true;
    }

    CImage* m_healthBackgroundImage;
    CImage* m_healthIconImage;
    i32 m_healthIconIndex;
    CImage* m_toolBackgroundImage;
    CImage* m_toolIconImage;
    i32 m_toolIconIndex;
    CImage* m_toyBackgroundImage;
    CImage* m_toyIconImage;
    i32 m_toyIconIndex;
    CImage* m_groupBackgroundImage;
    CImage* m_groupIconImage;
    i32 m_groupMarker;
    i32 m_playerIndex;
    i32 m_unitIndex;
    CImageSet* m_selectionFrames;
    CImage* m_selectionImage;
    i32 m_selectionFrameIndex;
    CImageSet* m_iconFrames;

    CTimer m_selectionAnimationClock;
};

class CSBI_WellGoo : public CSBI_Image {
public:
    CSBI_WellGoo() {
        m_kind = SBI_KIND_WELL_GOO;
        m_fillSurface = NULL;
    }

    RVA(0x00104bb0, 0x94)
    virtual ~CSBI_WellGoo() OVERRIDE {
        Term();
    }

    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) OVERRIDE;
    virtual i32 Init(
        CGruntzStatusBar* owner,
        CWap* host,
        i32 cmd,
        i32 tab,
        CRect rc,
        const char* key,
        i32 fillPercent
    ) OVERRIDE;
    virtual void Term() OVERRIDE;
    virtual i32 Update(unsigned long deltaMs) OVERRIDE;
    virtual i32 Draw() OVERRIDE;

    CDirectDrawSurface* m_fillSurface;
    CDDrawShadeBlit* m_fillBlitter;
    CImage* m_topImage;
    CImage* m_bottomImage;
    i32 m_fillPercent;
    i32 m_centerX;

    RECT m_fillSourceRect;
    RECT m_fillDestRect;
};

RVA(0x00104c80, 0x1f)
inline void CSBI_WellGoo::Term() {
    if (m_fillSurface != NULL) {
        m_world->GetDirectDrawMgr()->RemoveSurface(m_fillSurface);
        m_fillSurface = NULL;
    }
}

class CSBI_GruntMachine : public CStatusBarItem {
public:
    CSBI_GruntMachine() {
        m_kind = SBI_KIND_GRUNT_MACHINE;
        m_leftFrame = NULL;
        m_rightFrame = NULL;
        m_backgroundImage = NULL;
        m_machineFrames = NULL;
    }

    RVA(0x00104ce0, 0x55)
    virtual ~CSBI_GruntMachine() OVERRIDE {
        Term();
    }

    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) OVERRIDE;
    virtual void Term() OVERRIDE;
    virtual i32 Update(unsigned long deltaMs) OVERRIDE;
    virtual i32 Draw() OVERRIDE;

    i32 Init(
        CGruntzStatusBar* owner,
        CWap* host,
        i32 cmd,
        i32 tab,
        CRect rect,
        const char* frameSetName,
        i32 leftFrameIndex,
        i32 rightFrameIndex
    );

    void SetFrames(i32 leftFrameIndex, i32 rightFrameIndex);

    CImageSet* m_machineFrames;
    CImage* m_leftFrame;
    i32 m_leftFrameIndex;
    CImage* m_rightFrame;
    i32 m_rightFrameIndex;
    CImage* m_backgroundImage;
};

#endif // GRUNTZ_STATUSBARTABWIDGETS_H
