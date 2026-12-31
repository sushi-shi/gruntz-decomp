#ifndef GRUNTZ_STATUSBARTABWIDGETS_H
#define GRUNTZ_STATUSBARTABWIDGETS_H

#include <rva.h>

#include <DDrawMgr/DDrawDeviceManager.h>
#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <Gruntz/ClockInterval.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SBI_Image.h>
#include <Gruntz/SBI_ImageSet.h>
#include <Gruntz/SBI_MenuItem.h>
#include <Gruntz/SbiConfig.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SpriteRefTable.h>
#include <Gruntz/StatusBarItem.h>
#include <Image/CImage.h>
#include <Image/ImageSet.h>
#include <Ints.h>
#include <MakeRect.h>

#include <stddef.h>

class CDDSurface;
class CDDrawShadeBlit;
class CFileMemBase;
class CGameWorld;
class CImage;
class CImageSet;
class CStatusBarMgr;
struct CShadeTable;

class CSBI_WarlordHead : public CSBI_ImageSet {
public:
    CSBI_WarlordHead() {
        m_kind = SBI_KIND_WARLORD_HEAD;
        m_frameSet = NULL;
    }

    RVA(0x00104a00, 0x94)
    virtual ~CSBI_WarlordHead() OVERRIDE {
        Reset();
    }

    virtual i32 SerializeFields(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, i32 payload)
        OVERRIDE;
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
    ) OVERRIDE;

    i32 SetHeadShading(ShadeMode shadeMode, CShadeTable* shadeTable);

    i32 SetDisplayState(i32 state);

    i32 m_displayState;
};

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
        m_toyIconIndex = -1;
        m_toolIconIndex = -1;
        m_healthIconIndex = -1;
        m_groupMarker = 0;
        m_selectionFrames = NULL;
        m_selectionFrameIndex = -1;
        m_selectionImage = NULL;
    }

    RVA(0x00104b00, 0x55)
    virtual ~CSBI_StatzTabGruntBar() OVERRIDE {
        Reset();
    }

    virtual i32 SerializeFields(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, i32 payload)
        OVERRIDE;
    virtual void Reset() OVERRIDE;
    virtual i32 Refresh(i32 deltaMs) OVERRIDE;
    virtual i32 Render() OVERRIDE;

    i32 Initialize(
        CStatusBarMgr* owner,
        CGameWorld* host,
        SbiCommandId cmd,
        StatusBarTab tab,
        RECT rect,
        const char* iconSetName,
        i32 playerIndex,
        i32 unitIndex,
        i32 showSelectionGroup
    );

    i32 UpdateIcons();

    static b32
    UpdateIconImage(CImageSet* const& frames, i32 frameIndex, i32& previousIndex, CImage*& image);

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

    ClockInterval m_selectionAnimationClock;
};

class CSBI_WellGoo : public CSBI_Image {
public:
    CSBI_WellGoo() {
        m_kind = SBI_KIND_WELL_GOO;
        m_fillSurface = NULL;
    }

    RVA(0x00104bb0, 0x94)
    virtual ~CSBI_WellGoo() OVERRIDE {
        Reset();
    }

    virtual i32 SerializeFields(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, i32 payload)
        OVERRIDE;
    virtual i32 Setup(
        CStatusBarMgr* owner,
        CGameWorld* host,
        SbiCommandId cmd,
        StatusBarTab tab,
        RECT rc,
        const char* key,
        i32 fillPercent
    ) OVERRIDE;
    virtual void Reset() OVERRIDE;
    virtual i32 Refresh(i32 deltaMs) OVERRIDE;
    virtual i32 Render() OVERRIDE;

    CDDSurface* m_fillSurface;
    CDDrawShadeBlit* m_fillBlitter;
    CImage* m_topImage;
    CImage* m_bottomImage;
    i32 m_fillPercent;
    i32 m_centerX;

    RECT m_fillSourceRect;
    RECT m_fillDestRect;
};

RVA(0x00104c80, 0x1f)
inline void CSBI_WellGoo::Reset() {
    if (m_fillSurface != NULL) {
        m_host->GetDeviceManager()->RemoveSurface(m_fillSurface);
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
        Reset();
    }

    virtual i32 SerializeFields(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, i32 payload)
        OVERRIDE;
    virtual void Reset() OVERRIDE;
    virtual i32 Refresh(i32 deltaMs) OVERRIDE;
    virtual i32 Render() OVERRIDE;

    i32 Initialize(
        CStatusBarMgr* owner,
        CGameWorld* host,
        SbiCommandId cmd,
        StatusBarTab tab,
        RECT rect,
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
